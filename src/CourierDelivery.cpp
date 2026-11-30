#include "CourierDelivery.h"

#include "Order.h"

Price CourierDelivery::getCost(const Order&) const {
    return Price(50000);
}

std::string CourierDelivery::getEstimatedTime() const {
    return "1-2 days";
}

bool CourierDelivery::isAvailable(const Order& order) const {
    return order.getTotalWeight().getGrams() <= 20000;
}
