#include "OrderManager.h"

#include "Log.h"

#include <limits>
#include <stdexcept>

OrderManager::OrderManager(Limits limits, ILogger* const logger, int firstOrderId)
    : limits_(limits), logger_(logger), firstOrderId_(firstOrderId) {
    if (firstOrderId <= 0) {
        throw std::invalid_argument("Invalid first order ID");
    }
}

Order& OrderManager::createOrder(const std::string& customer, const std::vector<Product>& items,
                                 const std::string& region) {
    const auto account = customers_.find(customer);
    if (active_ >= limits_.total || limits_.perCustomer == 0 ||
        (account != customers_.end() && account->second.active >= limits_.perCustomer)) {
        throw std::domain_error("Active order limit reached");
    }
    if (orders_.size() > static_cast<std::size_t>(std::numeric_limits<int>::max() - firstOrderId_)) {
        throw std::overflow_error("Order IDs exhausted");
    }

    const int id = firstOrderId_ + static_cast<int>(orders_.size());
    auto& order = orders_.try_emplace(id, id, customer, region).first->second;
    try {
        for (const auto& item : items) {
            order.addItem(item);
        }
        order.subscribe(this);
        ++customers_[customer].active;
    } catch (...) {
        orders_.erase(id);
        throw;
    }
    ++active_;
    recordLog(logger_, LogLevel::Info, "ORDER", "Created ", order);
    return order;
}

void OrderManager::updateStatus(int orderId, OrderStatus status) {
    getOrder(orderId).setStatus(status);
}

void OrderManager::cancelOrder(int orderId) {
    updateStatus(orderId, OrderStatus::Cancelled);
}

Order& OrderManager::getOrder(int orderId) {
    const auto found = orders_.find(orderId);
    if (found == orders_.end()) {
        throw std::out_of_range("Unknown order #" + std::to_string(orderId));
    }
    return found->second;
}

void OrderManager::onOrderEvent(const OrderEvent& event) {
    const auto& order = orders_.at(event.orderId);
    auto& account = customers_.at(order.getCustomer());
    if (event.newStatus == OrderStatus::Paid) {
        const double amount = order.getTotalPrice();
        payments_.emplace_back(event.timestamp, amount);
        turnover_ += amount;
        account.bonuses += order.getCashback();
    }
    if (event.newStatus == OrderStatus::Cancelled || event.newStatus == OrderStatus::Delivered) {
        --account.active;
        --active_;
    }
    recordLog(logger_, LogLevel::Info, "ORDER", '#', event.orderId, " status changed from ",
              toString(event.oldStatus), " to ", toString(event.newStatus));
}

double OrderManager::getTurnover() const noexcept {
    return turnover_;
}

double OrderManager::getTurnover(TimePoint from, TimePoint until) const {
    if (from > until) {
        throw std::invalid_argument("Invalid reporting period");
    }
    double total = 0;
    for (const auto& [time, amount] : payments_) {
        if (from <= time && time < until) {
            total += amount;
        }
    }
    return total;
}

double OrderManager::getBonusBalance(const std::string& customer) const {
    return customers_.at(customer).bonuses;
}

std::size_t OrderManager::getCustomerCount() const noexcept {
    return customers_.size();
}

std::size_t OrderManager::getActiveCount() const noexcept {
    return active_;
}
