#include "OrderManager.h"

#include "Log.h"

#include <limits>
#include <stdexcept>

OrderManager::OrderManager(Limits limits, ILogger* const logger) : limits_(limits), logger_(logger) {}

Order& OrderManager::createOrder(const std::string& customer, const std::vector<OrderLine>& items) {
    return createOrder(customer, items, Options{});
}

Order& OrderManager::createOrder(const std::string& customer, const std::vector<OrderLine>& items,
                                 const Options& options) {
    const auto account = customers_.find(customer);
    if (active_ >= limits_.total || limits_.perCustomer == 0 ||
        (account != customers_.end() && account->second >= limits_.perCustomer)) {
        throw std::domain_error("Active order limit reached");
    }
    if (orders_.size() >= std::numeric_limits<int>::max()) {
        throw std::overflow_error("Order IDs exhausted");
    }

    const int id = static_cast<int>(orders_.size()) + 1;
    auto& order = orders_.try_emplace(id, id, customer, options.region, options.warehouse).first->second;
    try {
        for (const auto& item : items) {
            order.addItem(item);
        }
        std::vector<std::string> names;
        names.reserve(options.promotions.size());
        for (const auto& [name, promotion] : options.promotions) {
            order.applyDiscount(promotion.get());
            names.push_back(name);
        }
        if (options.delivery) {
            order.setDelivery(options.delivery);
            order.confirmQuote(options.deliveryName, std::move(names));
        }
        order.subscribe(this);
        ++customers_[customer];
    } catch (...) {
        orders_.erase(id);
        throw;
    }
    ++active_;
    recordLog(logger_, LogLevel::Info, "ORDER", "Created ", order);
    return order;
}

void OrderManager::updateStatus(int orderId, OrderStatus status) {
    findOrder(orderId).setStatus(status);
}

Order& OrderManager::findOrder(int id) {
    return const_cast<Order&>(getOrder(id));
}

const Order& OrderManager::getOrder(int id) const {
    const auto order = orders_.find(id);
    if (order == orders_.end()) {
        throw std::out_of_range("Unknown order ID " + std::to_string(id));
    }
    return order->second;
}

const std::map<int, Order>& OrderManager::getOrders() const noexcept {
    return orders_;
}

OrderManager::Limits OrderManager::getLimits() const noexcept {
    return limits_;
}

void OrderManager::validatePayment(Price amount) const {
    static_cast<void>(getTurnover() + amount);
}

void OrderManager::onOrderEvent(const OrderEvent& event) noexcept {
    if (event.newStatus == OrderStatus::Paid) {
        ++payments_;
    }
    if (event.newStatus == OrderStatus::Cancelled && event.oldStatus == OrderStatus::Paid) {
        ++refunds_;
    }
    if (event.newStatus == OrderStatus::Cancelled || event.newStatus == OrderStatus::Delivered) {
        --customers_.find(orders_.find(event.orderId)->second.getCustomer())->second;
        --active_;
    }
    recordLog(logger_, LogLevel::Info, "ORDER", '#', event.orderId, " status changed from ",
              toString(event.oldStatus), " to ", toString(event.newStatus));
}

Price OrderManager::getTurnover() const {
    return getTurnover(TimePoint::min(), TimePoint::max());
}

Price OrderManager::getTurnover(TimePoint from, TimePoint until) const {
    if (from > until) {
        throw std::invalid_argument("Invalid reporting period");
    }
    Price total;
    for (const auto& [id, order] : orders_) {
        const auto& payment = order.getPayment();
        if (payment && order.getStatus() != OrderStatus::Cancelled && from <= payment->time &&
            payment->time < until) {
            total = total + payment->amount;
        }
    }
    return total;
}

Price OrderManager::getBonusBalance(const std::string& customer) const {
    if (customers_.count(customer) == 0) {
        throw std::out_of_range("Unknown customer " + customer);
    }
    Price balance;
    for (const auto& [id, order] : orders_) {
        const auto& payment = order.getPayment();
        if (payment && order.getStatus() != OrderStatus::Cancelled && order.getCustomer() == customer) {
            balance = balance + payment->cashback;
        }
    }
    return balance;
}

std::size_t OrderManager::getCustomerCount() const noexcept {
    return customers_.size();
}

std::size_t OrderManager::getActiveCount() const noexcept {
    return active_;
}

std::size_t OrderManager::getPaymentCount() const noexcept {
    return payments_;
}

std::size_t OrderManager::getRefundCount() const noexcept {
    return refunds_;
}
