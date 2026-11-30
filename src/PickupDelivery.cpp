#include "PickupDelivery.h"

#include "Order.h"

Price PickupDelivery::getCost(const Order&) const {
    return Price();
}

std::string PickupDelivery::getEstimatedTime() const {
    return "1-3 days";
}

bool PickupDelivery::isAvailable(const Order&) const {
    return true;
}
