#include "Order.h"

#include <algorithm>
#include <cstdio>
#include <ostream>
#include <stdexcept>
#include <utility>

Order::Order(int id, const std::string& customer, const std::string& region, const std::string& warehouse)
    : id_(id), customer_(customer), region_(region), warehouse_(warehouse) {
    if (id <= 0 || customer.empty() || region.empty() || warehouse.empty()) {
        throw std::invalid_argument("Order ID, customer, region and warehouse are required");
    }
}

int Order::getId() const noexcept {
    return id_;
}

const std::string& Order::getCustomer() const noexcept {
    return customer_;
}

const std::string& Order::getRegion() const noexcept {
    return region_;
}

const std::string& Order::getWarehouse() const noexcept {
    return warehouse_;
}

const std::string& Order::getDeliveryName() const noexcept {
    return deliveryName_;
}

const std::vector<std::string>& Order::getPromotionNames() const noexcept {
    return promotionNames_;
}

const Delivery* Order::getDelivery() const noexcept {
    return delivery_.get();
}

OrderStatus Order::getStatus() const noexcept {
    return status_;
}

const std::vector<OrderLine>& Order::getItems() const noexcept {
    return items_;
}

Weight Order::getTotalWeight() const noexcept {
    return weight_;
}

Price Order::getTotalPrice() const {
    if (payment_) {
        return payment_->amount;
    }
    if (quote_) {
        return *quote_;
    }
    Price goods;
    for (const auto& item : items_) {
        goods = goods + item.getTotalPrice();
    }
    const Price shipping = delivery_ && !discounts_.freeDelivery ? delivery_->getCost(*this) : Price();
    return (goods + shipping).percentage(100 - discounts_.percent);
}

Price Order::getCashback() const {
    if (payment_) {
        return payment_->cashback;
    }
    return discounts_.cashbackRate == 0 ? Price() : getTotalPrice().percentage(discounts_.cashbackRate);
}

const std::optional<Order::Payment>& Order::getPayment() const noexcept {
    return payment_;
}

void Order::requireEditable() const {
    if (status_ != OrderStatus::Pending || quote_ || notifying_) {
        throw std::logic_error("Only an unconfirmed order draft can be edited");
    }
}

void Order::addItem(OrderLine item) {
    requireEditable();
    for (const auto& existing : items_) {
        if (existing.getId() == item.getId()) {
            throw std::invalid_argument("Duplicate product ID");
        }
    }
    const auto newWeight = weight_ + item.getTotalWeight();
    items_.push_back(std::move(item));
    const auto previousWeight = std::exchange(weight_, newWeight);
    try {
        if (delivery_ && !delivery_->isAvailable(*this)) {
            throw std::domain_error("Item exceeds delivery limits");
        }
    } catch (...) {
        weight_ = previousWeight;
        items_.pop_back();
        throw;
    }
}

void Order::removeItem(int productId) {
    requireEditable();
    const auto item = std::find_if(items_.begin(), items_.end(),
                                   [productId](const auto& value) { return value.getId() == productId; });
    if (item == items_.end()) {
        throw std::out_of_range("Unknown product");
    }
    weight_ = Weight::fromGrams(weight_.getGrams() - item->getTotalWeight().getGrams());
    items_.erase(item);
}

void Order::setDelivery(std::shared_ptr<const Delivery> delivery) {
    requireEditable();
    if (!delivery || !delivery->isAvailable(*this)) {
        throw std::domain_error("Delivery unavailable");
    }
    delivery_ = std::move(delivery);
}

void Order::applyDiscount(const Discount& discount) {
    requireEditable();
    discount.apply(*this);
}

void Order::setPercentDiscount(unsigned percent) {
    requireEditable();
    if (percent > 100) {
        throw std::invalid_argument("Percentage exceeds 100");
    }
    discounts_.percent = percent;
}

void Order::setCashbackRate(unsigned percent) {
    requireEditable();
    if (percent > 100) {
        throw std::invalid_argument("Percentage exceeds 100");
    }
    discounts_.cashbackRate = percent;
}

void Order::waiveDeliveryFee() {
    requireEditable();
    discounts_.freeDelivery = true;
}

void Order::confirmQuote(const std::string& deliveryName, std::vector<std::string> promotionNames) {
    requireEditable();
    deliveryName_ = deliveryName;
    promotionNames_ = std::move(promotionNames);
    quote_ = getTotalPrice();
}

void Order::setStatus(OrderStatus status) {
    if (notifying_) {
        throw std::logic_error("Order observers cannot change its status during notification");
    }
    const bool valid = (status_ == OrderStatus::Pending &&
                        (status == OrderStatus::Paid || status == OrderStatus::Cancelled)) ||
                       (status_ == OrderStatus::Paid &&
                        (status == OrderStatus::Shipped || status == OrderStatus::Cancelled)) ||
                       (status_ == OrderStatus::Shipped && status == OrderStatus::Delivered);
    if (!valid || (status == OrderStatus::Paid && items_.empty())) {
        throw std::logic_error("Invalid order transition");
    }
    if (status == OrderStatus::Shipped && (!delivery_ || !delivery_->isAvailable(*this))) {
        throw std::domain_error("Delivery unavailable");
    }

    const auto subscribers = observers_;
    const OrderEvent event{id_, status_, status, std::chrono::system_clock::now()};
    if (status == OrderStatus::Paid) {
        const auto amount = getTotalPrice();
        const Payment receipt{amount, amount.percentage(discounts_.cashbackRate), event.timestamp};
        validatePayment(subscribers, amount);
        payment_ = receipt;
    }
    status_ = status;
    notify(subscribers, event);
}

void Order::subscribe(IObserver* observer) {
    if (observer == nullptr) {
        throw std::invalid_argument("Missing observer");
    }
    if (std::find(observers_.begin(), observers_.end(), observer) == observers_.end()) {
        observers_.push_back(observer);
    }
}

void Order::unsubscribe(IObserver* observer) {
    const auto found = std::find(observers_.begin(), observers_.end(), observer);
    if (found != observers_.end()) {
        observers_.erase(found);
    }
}

void Order::validatePayment(const std::vector<IObserver*>& subscribers, Price amount) {
    notifying_ = true;
    try {
        for (const auto* const observer : subscribers) {
            if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) {
                observer->validatePayment(amount);
            }
        }
    } catch (...) {
        notifying_ = false;
        throw;
    }
    notifying_ = false;
}

void Order::notify(const std::vector<IObserver*>& subscribers, const OrderEvent& event) noexcept {
    notifying_ = true;
    for (auto* const observer : subscribers) {
        if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) {
            try {
                observer->onOrderEvent(event);
            } catch (...) {
                std::fputs("Order observer notification failed\n", stderr);
            }
        }
    }
    notifying_ = false;
}

Order& Order::operator+(const Discount& discount) {
    applyDiscount(discount);
    return *this;
}

Order& Order::operator+(OrderLine item) {
    addItem(std::move(item));
    return *this;
}

Order& Order::operator-(int productId) {
    removeItem(productId);
    return *this;
}

Price Order::operator*(unsigned copies) const {
    return getTotalPrice() * copies;
}

std::ostream& operator<<(std::ostream& stream, const Order& order) {
    return stream << '#' << order.getId() << ' ' << order.getCustomer() << " | "
                  << toString(order.getStatus()) << " | " << order.getTotalWeight() << " kg | "
                  << order.getTotalPrice() << " RUB";
}
