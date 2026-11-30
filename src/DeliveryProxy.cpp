#include "DeliveryProxy.h"

#include "LoggingProxy.h"
#include "Order.h"

#include <stdexcept>

DeliveryProxy::DeliveryProxy(std::shared_ptr<const Delivery> delivery, Weight maxWeight,
                             std::set<std::string> regions)
    : realDelivery_(std::move(delivery)), maxWeight_(maxWeight), regions_(std::move(regions)) {
    if (!realDelivery_ || regions_.empty()) {
        throw std::invalid_argument("Invalid delivery configuration");
    }
}

bool DeliveryProxy::isAvailable(const Order& order) const {
    return enabled_ && order.getTotalWeight().getGrams() <= maxWeight_.getGrams() &&
           regions_.count(order.getRegion()) != 0 && realDelivery_->isAvailable(order);
}

std::string DeliveryProxy::getEstimatedTime() const {
    return realDelivery_->getEstimatedTime();
}

Weight DeliveryProxy::getMaxWeight() const noexcept {
    return maxWeight_;
}

const std::set<std::string>& DeliveryProxy::getRegions() const noexcept {
    return regions_;
}

bool DeliveryProxy::isEnabled() const noexcept {
    return enabled_;
}

void DeliveryProxy::setEnabled(bool enabled) noexcept {
    if (enabled_ != enabled) {
        enabled_ = enabled;
        costs_.clear();
    }
}

Price DeliveryProxy::getCost(const Order& order) const {
    if (!isAvailable(order)) {
        throw std::domain_error("Delivery unavailable");
    }
    const auto key = std::make_pair(order.getRegion(), order.getTotalWeight().getGrams());
    const auto cached = costs_.find(key);
    if (cached != costs_.end()) {
        return cached->second;
    }
    return costs_.emplace(key, realDelivery_->getCost(order)).first->second;
}
