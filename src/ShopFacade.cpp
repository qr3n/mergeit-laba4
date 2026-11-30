#include "ShopFacade.h"

#include "CommandInput.h"
#include "CourierDelivery.h"
#include "DeliveryProxy.h"
#include "Log.h"
#include "PickupDelivery.h"
#include "PostDelivery.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {
std::shared_ptr<const Delivery> createDelivery(std::string_view method) {
    if (method == "courier") {
        return std::make_shared<DeliveryProxy>(std::make_shared<CourierDelivery>(), 20,
                                               std::set<std::string>{"local"});
    }
    if (method == "post") {
        return std::make_shared<PostDelivery>();
    }
    if (method == "pickup") {
        return std::make_shared<PickupDelivery>();
    }
    throw std::invalid_argument("Unknown delivery method: " + std::string(method));
}
}

ShopFacade::ShopFacade() : ShopFacade(std::make_shared<LoggingProxy>()) {}

ShopFacade::ShopFacade(std::shared_ptr<LoggingProxy> logger, OrderManager::Limits limits)
    : logger_(std::move(logger)),
      main_("Main", logger_ ? *logger_ : throw std::invalid_argument("Missing shop logger")),
      secondary_("Secondary", *logger_),
      orders_(limits, logger_.get(), 101),
      prices_(*logger_),
      errors_(*logger_) {
    registerCommands();
}

bool ShopFacade::processInput(const std::string& command, const std::string& actor) {
    try {
        CommandInput input(command);
        if (!input.hasNext()) {
            return true;
        }
        const auto verb = input.readWord("command");
        if (verb != "set_logger" && verb != "set_format") {
            recordLog(logger_.get(), LogLevel::Info, "USER", command, " (user: ", actor, ')');
        }
        commands_->handle(verb, input, actor);
        return true;
    } catch (const std::exception& error) {
        errors_.reportError(command, error.what());
        return false;
    }
}

void ShopFacade::addHandler(std::string_view verb, CommandHandler::Action action) {
    commands_ = std::make_unique<CommandHandler>(verb, std::move(action), std::move(commands_));
}

void ShopFacade::registerCommands() {
    addHandler("set_logger", [this](CommandInput& input, const std::string&) {
        const auto type = input.readWord("log destination");
        const auto path = type == "file" ? input.readWord("log file path") : std::string{};
        input.requireEnd();
        logger_->setLoggerFromString(type, path);
    });
    addHandler("set_format", [this](CommandInput& input, const std::string&) {
        const auto type = input.readWord("log format");
        input.requireEnd();
        logger_->setFormatterFromString(type);
    });
    addHandler("add", [this](CommandInput& input, const std::string&) { addProduct(input); });
    addHandler("create", [this](CommandInput& input, const std::string& actor) { createOrder(input, actor); });
    addHandler("change", [this](CommandInput& input, const std::string& actor) { changePrice(input, actor); });
    addHandler("pay", [this](CommandInput& input, const std::string&) {
        changeOrderStatus(input, OrderStatus::Paid);
    });
    addHandler("cancel", [this](CommandInput& input, const std::string&) {
        changeOrderStatus(input, OrderStatus::Cancelled);
    });
    addHandler("deliver", [this](CommandInput& input, const std::string&) {
        changeOrderStatus(input, OrderStatus::Delivered);
    });
    addHandler("ship", [this](CommandInput& input, const std::string&) {
        const auto subject = input.readWord("order or stock");
        if (subject == "order") {
            const int id = input.readNumber<int>("order ID");
            input.requireEnd();
            orders_.updateStatus(id, OrderStatus::Shipped);
            main_.shipOrder(orders_.getOrder(id));
        } else if (subject == "stock") {
            removeStock(input, StockRemoval::Shipment);
        } else {
            throw std::invalid_argument("Expected order or stock");
        }
    });
    addHandler("set_delivery", [this](CommandInput& input, const std::string&) { setDelivery(input); });
    addHandler("receive", [this](CommandInput& input, const std::string&) { receiveStock(input); });
    addHandler("move", [this](CommandInput& input, const std::string&) { moveStock(input); });
    addHandler("write_off", [this](CommandInput& input, const std::string&) {
        input.expect("stock");
        removeStock(input, StockRemoval::WriteOff);
    });
    addHandler("show", [this](CommandInput& input, const std::string&) { show(input); });
    addHandler("status", [this](CommandInput& input, const std::string&) {
        input.requireEnd();
        recordLog(logger_.get(), LogLevel::Info, "ORDER", "Active orders: ", orders_.getActiveCount(),
                  " | turnover: ", orders_.getTurnover(), " RUB");
    });
}

void ShopFacade::addProduct(CommandInput& input) {
    input.expect("product");
    const auto name = input.readWord("product name");
    const double price = input.readNumber<double>("price");
    const int quantity = input.readNumber<int>("quantity");
    const double weight = input.hasNext() ? input.readNumber<double>("unit weight") : 1;
    input.requireEnd();

    const auto sameName = [&name](const auto& entry) { return entry.second.getName() == name; };
    if (std::any_of(catalog_.begin(), catalog_.end(), sameName)) {
        throw std::invalid_argument("Product already exists: " + name);
    }
    if (catalog_.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::overflow_error("Product IDs exhausted");
    }

    const int id = static_cast<int>(catalog_.size()) + 1;
    const auto type = ProductType::create(name, weight, price);
    const auto entry = catalog_.try_emplace(id, id, type, 1).first;
    try {
        main_.addProduct(entry->second, quantity);
    } catch (...) {
        catalog_.erase(entry);
        throw;
    }
}

void ShopFacade::createOrder(CommandInput& input, const std::string& actor) {
    input.expect("order");
    std::map<int, int> quantities;
    std::string region = "local";
    while (input.hasNext()) {
        const auto item = input.readWord("product ID or region");
        if (item == "--region") {
            region = input.readWord("region");
            input.requireEnd();
            break;
        }
        const auto separator = item.find(':');
        const auto spec = std::string_view(item);
        const int id = CommandInput::parseNumber<int>(spec.substr(0, separator), "product ID");
        const int quantity = separator == std::string_view::npos
            ? 1 : CommandInput::parseNumber<int>(spec.substr(separator + 1), "quantity");
        auto& ordered = quantities[id];
        if (quantity <= 0 || quantity > std::numeric_limits<int>::max() - ordered) {
            throw std::invalid_argument("Invalid order quantity");
        }
        ordered += quantity;
    }
    if (quantities.empty()) {
        throw std::invalid_argument("At least one product is required");
    }
    std::vector<Product> items;
    items.reserve(quantities.size());
    for (const auto& [id, quantity] : quantities) {
        items.push_back(main_.prepareOrderItem(findProduct(id), quantity));
    }
    const auto& order = orders_.createOrder(actor, items, region);
    main_.reserveOrder(order);
}

void ShopFacade::changePrice(CommandInput& input, const std::string& actor) {
    input.expect("price");
    const auto name = input.readWord("product name");
    const double price = input.readNumber<double>("price");
    input.requireEnd();
    const auto found = std::find_if(catalog_.begin(), catalog_.end(), [&name](const auto& entry) {
        return entry.second.getName() == name;
    });
    if (found == catalog_.end()) {
        throw std::out_of_range("Unknown product: " + name);
    }
    prices_.changePrice(found->second, price, actor);
}

void ShopFacade::changeOrderStatus(CommandInput& input, OrderStatus status) {
    input.expect("order");
    const int id = input.readNumber<int>("order ID");
    input.requireEnd();
    if (status == OrderStatus::Cancelled) {
        orders_.cancelOrder(id);
        main_.releaseOrder(orders_.getOrder(id));
    } else {
        orders_.updateStatus(id, status);
    }
}

void ShopFacade::receiveStock(CommandInput& input) {
    input.expect("stock");
    auto& warehouse = findWarehouse(input.readWord("warehouse"));
    const auto& product = findProduct(input.readNumber<int>("product ID"));
    const int quantity = input.readNumber<int>("quantity");
    input.requireEnd();
    warehouse.addProduct(product, quantity);
}

void ShopFacade::removeStock(CommandInput& input, StockRemoval reason) {
    auto& warehouse = findWarehouse(input.readWord("warehouse"));
    const auto& product = findProduct(input.readNumber<int>("product ID"));
    const int quantity = input.readNumber<int>("quantity");
    input.requireEnd();
    warehouse.removeProduct(product, quantity, reason);
}

void ShopFacade::moveStock(CommandInput& input) {
    input.expect("stock");
    auto& from = findWarehouse(input.readWord("source warehouse"));
    auto& to = findWarehouse(input.readWord("destination warehouse"));
    const auto& product = findProduct(input.readNumber<int>("product ID"));
    const int quantity = input.readNumber<int>("quantity");
    input.requireEnd();
    from.moveProduct(to, product, quantity);
}

void ShopFacade::setDelivery(CommandInput& input) {
    const int id = input.readNumber<int>("order ID");
    const auto method = input.readWord("delivery method");
    input.requireEnd();
    try {
        createDelivery(method) << orders_.getOrder(id);
    } catch (const std::domain_error& error) {
        throw std::domain_error("Order #" + std::to_string(id) + ": " + error.what());
    }
    recordLog(logger_.get(), LogLevel::Info, "ORDER", '#', id, " assigned delivery ", method);
}

void ShopFacade::show(CommandInput& input) {
    const auto subject = input.readWord("warehouse or order");
    if (subject == "warehouse") {
        const auto name = input.hasNext() ? input.readWord("warehouse") : "Main";
        input.requireEnd();
        recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", findWarehouse(name));
    } else if (subject == "order") {
        const int id = input.readNumber<int>("order ID");
        input.requireEnd();
        recordLog(logger_.get(), LogLevel::Info, "ORDER", orders_.getOrder(id));
    } else {
        throw std::invalid_argument("Expected warehouse or order");
    }
}

const Product& ShopFacade::findProduct(int id) const {
    const auto found = catalog_.find(id);
    if (found == catalog_.end()) {
        throw std::out_of_range("Unknown product #" + std::to_string(id));
    }
    return found->second;
}

Warehouse& ShopFacade::findWarehouse(const std::string& name) {
    if (name == "Main") {
        return main_;
    }
    if (name == "Secondary") {
        return secondary_;
    }
    throw std::out_of_range("Unknown warehouse: " + name);
}
