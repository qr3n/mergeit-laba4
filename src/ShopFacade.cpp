#include "ShopFacade.h"

#include "Log.h"

#include <utility>

ShopFacade::ShopFacade(OrderManager::Limits limits, std::string actor)
    : logger_(std::make_shared<LoggingProxy>()), errors_(*logger_), prices_(*logger_), actor_(std::move(actor)),
      orders_(limits, logger_.get()), mediator_(inventory_, orders_, settings_) {}

void ShopFacade::logCommand(std::string_view command) const noexcept {
    recordLog(logger_.get(), LogLevel::Info, "USER", command, " (user: ", actor_, ')');
}

void ShopFacade::reportError(std::string_view command, std::string_view message) const noexcept {
    errors_.reportError(command, message);
}

void ShopFacade::setLogger(std::string_view type, const std::string& path) {
    logger_->setLoggerFromString(type, path);
}

void ShopFacade::setLogFormat(std::string_view type) {
    logger_->setFormatterFromString(type);
}

void ShopFacade::logWarehouse(const std::string& name) const {
    const auto& warehouse = getWarehouse(name);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", name, " | ", warehouse);
}

int ShopFacade::addProduct(const Inventory::NewProduct& data) {
    const int id = inventory_.addProduct(data);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", data.warehouse, " received ",
              inventory_.getProduct(data.warehouse, id));
    return id;
}

void ShopFacade::setPrice(const std::string& warehouse, int id, Price price) {
    prices_.changePrice(inventory_.getProduct(warehouse, id), price, actor_);
}

void ShopFacade::changeQuantity(const std::string& warehouse, int id, int delta) {
    inventory_.getProduct(warehouse, id).changeQuantity(delta);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", warehouse, " updated stock | ",
              inventory_.getProduct(warehouse, id));
}

void ShopFacade::moveProduct(const std::string& source, int id, const std::string& destination) {
    inventory_.transferProduct(source, id, destination);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", "Moved product #", id, " from ", source, " to ", destination);
}

void ShopFacade::removeProduct(const std::string& warehouse, int id) {
    inventory_.removeProduct(warehouse, id);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", warehouse, " wrote off product #", id);
}

const Order& ShopFacade::createOrder(const OrderMediator::Request& request) {
    const auto& order = mediator_.createOrder(request);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", request.warehouse, " reserved stock for order #", order.getId());
    return order;
}

void ShopFacade::confirmPayment(int id) {
    mediator_.confirmPayment(id);
}

void ShopFacade::cancelOrder(int id) {
    mediator_.cancelOrder(id);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", getOrder(id).getWarehouse(), " released stock for order #", id);
}

void ShopFacade::shipOrder(int id) {
    mediator_.shipOrder(id);
    recordLog(logger_.get(), LogLevel::Info, "WAREHOUSE", getOrder(id).getWarehouse(), " shipped stock for order #", id);
}

void ShopFacade::confirmDelivery(int id) {
    mediator_.confirmDelivery(id);
}

const Inventory::Warehouses& ShopFacade::getWarehouses() const noexcept {
    return inventory_.getWarehouses();
}

const Warehouse& ShopFacade::getWarehouse(const std::string& name) const {
    return inventory_.getWarehouse(name);
}

const std::map<int, Order>& ShopFacade::getOrders() const noexcept {
    return orders_.getOrders();
}

const Order& ShopFacade::getOrder(int id) const {
    return orders_.getOrder(id);
}

std::vector<ShopSettings::DeliveryOption> ShopFacade::getDeliveries() const {
    return settings_.getDeliveries();
}

std::vector<std::string> ShopFacade::getPromotions() const {
    return settings_.getPromotions();
}

const Inventory::Factories& ShopFacade::getFactories() {
    return Inventory::getFactories();
}

OrderManager::Limits ShopFacade::getOrderLimits() const noexcept {
    return orders_.getLimits();
}

ShopFacade::Statistics ShopFacade::getStatistics() const {
    return {orders_.getTurnover(), orders_.getCustomerCount(), orders_.getActiveCount(),
            orders_.getPaymentCount(), orders_.getRefundCount()};
}

Price ShopFacade::getBonusBalance(const std::string& customer) const {
    return orders_.getBonusBalance(customer);
}

void ShopFacade::setDeliveryEnabled(const std::string& name, bool enabled) {
    settings_.setDeliveryEnabled(name, enabled);
}
