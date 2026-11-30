#include "Warehouse.h"

#include "Log.h"
#include "Order.h"

#include <limits>
#include <ostream>
#include <stdexcept>

Warehouse::Warehouse(const std::string& name, ILogger& logger)
    : name_(name), logger_(logger) {}

int Warehouse::getAvailable(int productId) const {
    const auto found = stock_.find(productId);
    return found == stock_.end() ? 0 : found->second.total - found->second.reserved;
}

void Warehouse::requireAvailable(const Product& product, int quantity) const {
    if (quantity <= 0) {
        throw std::invalid_argument("Stock quantity must be positive");
    }
    const int available = getAvailable(product.getId());
    if (quantity > available) {
        throw std::domain_error("Insufficient stock of " + product.getName() + " at " + name_ +
                                " (requested " + std::to_string(quantity) +
                                ", available " + std::to_string(available) + ')');
    }
}

void Warehouse::receive(const Product& product, int quantity) {
    if (quantity <= 0) {
        throw std::invalid_argument("Stock quantity must be positive");
    }

    const auto found = stock_.find(product.getId());
    if (found == stock_.end()) {
        stock_.emplace(product.getId(), Stock{product.getName(), quantity});
        return;
    }
    auto& entry = found->second;
    if (entry.name != product.getName()) {
        throw std::invalid_argument("Conflicting product ID");
    }
    if (quantity > std::numeric_limits<int>::max() - entry.total) {
        throw std::overflow_error("Stock capacity exceeded at " + name_);
    }
    entry.total += quantity;
}

void Warehouse::addProduct(const Product& product, int quantity) {
    const auto batch = product.withQuantity(quantity);
    receive(product, quantity);
    recordLog(&logger_, LogLevel::Info, "WAREHOUSE", name_, " received ",
              batch, " | available ", getAvailable(product.getId()));
}

void Warehouse::removeProduct(const Product& product, int quantity, StockRemoval reason) {
    requireAvailable(product, quantity);
    stock_.at(product.getId()).total -= quantity;
    const auto* const operation = reason == StockRemoval::Shipment ? " shipped " : " wrote off ";
    recordLog(&logger_, LogLevel::Info, "WAREHOUSE", name_, operation, quantity, " units of ",
              product.getName(), " | available ", getAvailable(product.getId()));
}

void Warehouse::moveProduct(Warehouse& destination, const Product& product, int quantity) {
    if (this == &destination) {
        throw std::invalid_argument("Specify two different warehouses");
    }
    requireAvailable(product, quantity);
    destination.receive(product, quantity);
    stock_.at(product.getId()).total -= quantity;
    recordLog(&logger_, LogLevel::Info, "WAREHOUSE", "Moved ", quantity, " units of ", product.getName(),
              " from ", name_, " to ", destination.name_);
}

Product Warehouse::prepareOrderItem(const Product& product, int quantity) const {
    requireAvailable(product, quantity);
    return product.withQuantity(quantity);
}

void Warehouse::reserveOrder(const Order& order) {
    for (const auto& item : order.getItems()) {
        requireAvailable(*item, item->getQuantity());
    }
    for (const auto& item : order.getItems()) {
        stock_.at(item->getId()).reserved += item->getQuantity();
    }
    recordLog(&logger_, LogLevel::Info, "WAREHOUSE", name_, " reserved stock for order #", order.getId());
}

void Warehouse::releaseOrder(const Order& order) {
    finishReservation(order, false);
}

void Warehouse::shipOrder(const Order& order) {
    finishReservation(order, true);
}

void Warehouse::finishReservation(const Order& order, bool shipped) {
    for (const auto& item : order.getItems()) {
        if (stock_.at(item->getId()).reserved < item->getQuantity()) {
            throw std::logic_error("Missing reservation for order #" + std::to_string(order.getId()));
        }
    }
    for (const auto& item : order.getItems()) {
        auto& entry = stock_.at(item->getId());
        entry.reserved -= item->getQuantity();
        if (shipped) {
            entry.total -= item->getQuantity();
        }
    }
    const auto* const operation = shipped ? " shipped stock for order #" : " released stock for order #";
    recordLog(&logger_, LogLevel::Info, "WAREHOUSE", name_, operation, order.getId());
}

std::ostream& operator<<(std::ostream& output, const Warehouse& warehouse) {
    output << "Warehouse " << warehouse.name_ << " | stock";
    for (const auto& item : warehouse.stock_) {
        const auto& entry = item.second;
        output << ' ' << entry.name << '=' << entry.total - entry.reserved;
    }
    return output;
}
