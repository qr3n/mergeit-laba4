#include "CommandParser.h"

#include "ShopFacade.h"
#include "ShopView.h"

#include <cctype>
#include <charconv>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
using Tokens = CommandHandler::Tokens;
using Entry = CommandHandler::Entry;

bool isSpace(char value) {
    return std::isspace(static_cast<unsigned char>(value)) != 0;
}

Tokens tokenize(std::string_view line) {
    Tokens result;
    for (std::size_t position = 0; position < line.size();) {
        if (isSpace(line[position])) {
            ++position;
            continue;
        }
        std::string token;
        if (line[position] == '"') {
            ++position;
            while (position < line.size() && line[position] != '"') {
                if (line[position] == '\\') {
                    ++position;
                    if (position == line.size() || (line[position] != '"' && line[position] != '\\')) {
                        throw std::invalid_argument("Invalid arguments: unsupported escape in quoted text");
                    }
                }
                token += line[position++];
            }
            if (position == line.size()) {
                throw std::invalid_argument("Invalid arguments: unclosed quoted text");
            }
            ++position;
            if (position < line.size() && !isSpace(line[position])) {
                throw std::invalid_argument("Invalid arguments: expected a space after quoted text");
            }
        } else {
            while (position < line.size() && !isSpace(line[position])) {
                if (line[position] == '"') {
                    throw std::invalid_argument("Invalid arguments: quote must start a token");
                }
                token += line[position++];
            }
        }
        result.push_back(std::move(token));
    }
    return result;
}

template <class Integer> Integer parseInteger(std::string_view token) {
    if (token.empty()) {
        throw std::invalid_argument("Expected an integer");
    }
    Integer value{};
    const auto* const first = token.data();
    const auto* const last = first + token.size();
    const auto parsed = std::from_chars(first, last, value);
    if (parsed.ec != std::errc{} || parsed.ptr != last) {
        throw std::invalid_argument("Expected an integer in range, got " + std::string(token));
    }
    return value;
}

int positiveInteger(std::string_view token) {
    const int value = parseInteger<int>(token);
    if (value <= 0) {
        throw std::invalid_argument("Expected a positive integer, got " + std::string(token));
    }
    return value;
}

int stockDelta(std::string_view token) {
    if (!token.empty() && token.front() == '+') {
        token.remove_prefix(1);
        if (token.empty() || token.front() < '0' || token.front() > '9') {
            throw std::invalid_argument("Expected digits after +");
        }
    }
    return parseInteger<int>(token);
}

std::int64_t fixedPoint(std::string_view token, std::size_t decimals) {
    const auto dot = token.find('.');
    const auto whole = token.substr(0, dot);
    const auto fraction = dot == std::string_view::npos ? std::string_view{} : token.substr(dot + 1);
    if (whole.empty() || (dot != std::string_view::npos && fraction.empty()) || fraction.size() > decimals ||
        whole.find_first_not_of("0123456789") != std::string_view::npos ||
        fraction.find_first_not_of("0123456789") != std::string_view::npos) {
        throw std::invalid_argument("Invalid decimal " + std::string(token));
    }
    std::string digits(whole);
    digits.append(fraction);
    digits.append(decimals - fraction.size(), '0');
    return parseInteger<std::int64_t>(digits);
}

std::vector<std::string> parsePromotions(std::string_view token) {
    std::vector<std::string> result;
    if (token == "none") {
        return result;
    }
    for (;;) {
        const auto comma = token.find(',');
        const auto promotion = token.substr(0, comma);
        if (promotion.empty() || promotion == "none") {
            throw std::invalid_argument("Expected promotion names separated by commas or none");
        }
        result.emplace_back(promotion);
        if (comma == std::string_view::npos) {
            return result;
        }
        token.remove_prefix(comma + 1);
    }
}

OrderMediator::RequestedItem parseItem(std::string_view token) {
    const auto colon = token.find(':');
    if (colon == std::string_view::npos) {
        throw std::invalid_argument("Expected an order line in ID:COUNT format");
    }
    return {positiveInteger(token.substr(0, colon)), Quantity(positiveInteger(token.substr(colon + 1)))};
}

std::vector<Entry> productCommands() {
    return {{"add", "product", "add product WAREHOUSE FACTORY NAME PRICE QUANTITY WEIGHT", 6, 6,
             [](const Tokens& args) {
                 if (args[2].empty()) {
                     throw std::invalid_argument("Product name is required");
                 }
                 const Inventory::NewProduct data{args[0],
                                                  args[1],
                                                  args[2],
                                                  Price(fixedPoint(args[3], 2)),
                                                  Quantity(parseInteger<int>(args[4])),
                                                  Weight::fromGrams(fixedPoint(args[5], 3))};
                 return std::make_unique<ActionCommand>([data](ShopFacade& shop, std::ostream& output) {
                     const int id = shop.addProduct(data);
                     output << "Added product #" << id << " to " << data.warehouse << '\n';
                 });
             }},
            {"set", "price", "set price WAREHOUSE PRODUCT_ID PRICE", 3, 3,
             [](const Tokens& args) {
                 return std::make_unique<ActionCommand>(
                     [warehouse = args[0], id = positiveInteger(args[1]),
                      price = Price(fixedPoint(args[2], 2))](ShopFacade& shop, std::ostream& output) {
                         shop.setPrice(warehouse, id, price);
                         output << "Product #" << id << " price: " << price << " RUB\n";
                     });
             }},
            {"change", "quantity", "change quantity WAREHOUSE PRODUCT_ID DELTA", 3, 3,
             [](const Tokens& args) {
                 return std::make_unique<ActionCommand>(
                     [warehouse = args[0], id = positiveInteger(args[1]),
                      delta = stockDelta(args[2])](ShopFacade& shop, std::ostream& output) {
                         shop.changeQuantity(warehouse, id, delta);
                         output << "Updated quantity of product #" << id << '\n';
                     });
             }},
            {"move", "product", "move product SOURCE PRODUCT_ID DESTINATION", 3, 3,
             [](const Tokens& args) {
                 return std::make_unique<ActionCommand>(
                     [source = args[0], id = positiveInteger(args[1]),
                      destination = args[2]](ShopFacade& shop, std::ostream& output) {
                         shop.moveProduct(source, id, destination);
                         output << "Product #" << id << " is in " << destination << '\n';
                     });
             }},
            {"remove", "product", "remove product WAREHOUSE PRODUCT_ID", 2, 2, [](const Tokens& args) {
                 return std::make_unique<ActionCommand>([warehouse = args[0], id = positiveInteger(args[1])](
                                                            ShopFacade& shop, std::ostream& output) {
                     shop.removeProduct(warehouse, id);
                     output << "Removed product #" << id << '\n';
                 });
             }}};
}

CommandPtr statusCommand(int id, void (ShopFacade::*operation)(int)) {
    return std::make_unique<ActionCommand>([id, operation](ShopFacade& shop, std::ostream& output) {
        (shop.*operation)(id);
        output << "Order #" << id << ": " << toString(shop.getOrder(id).getStatus()) << '\n';
    });
}

std::vector<Entry> orderCommands() {
    return {
        {"create", "order", "create order WAREHOUSE CUSTOMER REGION DELIVERY PROMOTIONS PRODUCT_ID:COUNT ...",
         6, std::numeric_limits<std::size_t>::max(),
         [](const Tokens& args) {
             if (args[0].empty() || args[1].empty() || args[2].empty() || args[3].empty()) {
                 throw std::invalid_argument("Warehouse, customer, region and delivery are required");
             }
             OrderMediator::Request request{args[0], args[1], args[2], args[3], parsePromotions(args[4]), {}};
             for (auto item = args.begin() + 5; item != args.end(); ++item) {
                 request.items.push_back(parseItem(*item));
             }
             return std::make_unique<ActionCommand>(
                 [request = std::move(request)](ShopFacade& shop, std::ostream& output) {
                     ShopView::showOrder(shop.createOrder(request), output);
                 });
         }},
        {"confirm", "payment", "confirm payment ORDER_ID", 1, 1,
         [](const Tokens& args) {
             return statusCommand(positiveInteger(args[0]), &ShopFacade::confirmPayment);
         }},
        {"cancel", "order", "cancel order ORDER_ID", 1, 1,
         [](const Tokens& args) {
             return statusCommand(positiveInteger(args[0]), &ShopFacade::cancelOrder);
         }},
        {"ship", "order", "ship order ORDER_ID", 1, 1,
         [](const Tokens& args) { return statusCommand(positiveInteger(args[0]), &ShopFacade::shipOrder); }},
        {"confirm", "delivery", "confirm delivery ORDER_ID", 1, 1, [](const Tokens& args) {
             return statusCommand(positiveInteger(args[0]), &ShopFacade::confirmDelivery);
         }}};
}
}

CommandParser::CommandParser()
    : information_(
          {{"set_logger", "", "set_logger console|null|file [PATH]", 1, 2,
            [](const Tokens& args) {
                return std::make_unique<ActionCommand>(
                    [type = args[0], path = args.size() == 2 ? args[1] : std::string{}](ShopFacade& shop, std::ostream&) {
                        shop.setLogger(type, path);
                    });
            }},
           {"set_format", "", "set_format text|json|csv", 1, 1,
            [](const Tokens& args) {
                return std::make_unique<ActionCommand>(
                    [type = args[0]](ShopFacade& shop, std::ostream&) { shop.setLogFormat(type); });
            }},
           {"show", "products", "show products [WAREHOUSE]", 0, 1,
            [](const Tokens& args) {
                return std::make_unique<ActionCommand>(
                    [warehouse = args.empty() ? std::nullopt : std::optional(args[0])](ShopFacade& shop,
                                                                                       std::ostream& output) {
                        ShopView::showProducts(shop, warehouse, output);
                    });
            }},
           {"show", "warehouse", "show warehouse [WAREHOUSE]", 0, 1,
            [](const Tokens& args) {
                return std::make_unique<ActionCommand>(
                    [name = args.empty() ? "main" : args[0]](ShopFacade& shop, std::ostream&) {
                        shop.logWarehouse(name);
                    });
            }},
           {"show", "orders", "show orders [ORDER_ID]", 0, 1,
            [](const Tokens& args) {
                return std::make_unique<ActionCommand>(
                    [id = args.empty() ? std::nullopt : std::optional(positiveInteger(args[0]))](
                        ShopFacade& shop, std::ostream& output) { ShopView::showOrders(shop, id, output); });
            }},
           {"show", "statistics", "show statistics [CUSTOMER]", 0, 1,
            [](const Tokens& args) {
                return std::make_unique<ActionCommand>(
                    [customer = args.empty() ? std::nullopt : std::optional(args[0])](ShopFacade& shop,
                                                                                      std::ostream& output) {
                        ShopView::showStatistics(shop, customer, output);
                    });
            }},
           {"show", "settings", "show settings", 0, 0,
            [](const Tokens&) {
                return std::make_unique<ActionCommand>(
                    [](ShopFacade& shop, std::ostream& output) { ShopView::showSettings(shop, output); });
            }},
           {"set", "delivery", "set delivery DELIVERY on|off", 2, 2,
            [](const Tokens& args) {
                if (args[1] != "on" && args[1] != "off") {
                    throw std::invalid_argument("Expected on or off");
                }
                return std::make_unique<ActionCommand>(
                    [name = args[0], enabled = args[1] == "on"](ShopFacade& shop, std::ostream& output) {
                        shop.setDeliveryEnabled(name, enabled);
                        output << "Delivery " << name << ": " << (enabled ? "on" : "off") << '\n';
                    });
            }},
           {"help", "", "help", 0, 0,
            [this](const Tokens&) {
                return std::make_unique<ActionCommand>(
                    [help = getHelp()](ShopFacade&, std::ostream& output) { output << help; });
            }},
           {"exit", "", "exit", 0, 0,
            [](const Tokens&) {
                return std::make_unique<ActionCommand>([](ShopFacade&, std::ostream&) {},
                                                       Command::Result::Exit);
            }}}),
      orders_(orderCommands(), &information_), products_(productCommands(), &orders_) {}

CommandPtr CommandParser::parse(std::string_view line) const {
    const auto tokens = tokenize(line);
    if (tokens.empty()) {
        return nullptr;
    }
    auto command = products_.handle(tokens);
    if (!command) {
        throw std::invalid_argument("Unknown command. Use help for available commands");
    }
    return command;
}

std::string CommandParser::getHelp() const {
    std::ostringstream output;
    output << "Commands\n";
    products_.writeHelp(output);
    output << "Prices are RUB (e.g. 1000.00), weights are kg (e.g. 0.250). "
              "QUANTITY is nonnegative, COUNT is positive, DELTA is signed.\n"
              "Quote text containing spaces with double quotes. "
              "PROMOTIONS is a comma-separated list or none. Use show settings for valid names.\n"
              "Errors begin with Error: and leave the previous state intact.\n";
    return output.str();
}
