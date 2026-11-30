#include "PostDelivery.h"

#include "Order.h"

Price PostDelivery::getCost(const Order&) const {
    return Price(20000);
}

std::string PostDelivery::getEstimatedTime() const {
    return "5-10 days";
}

bool PostDelivery::isAvailable(const Order& order) const {
    return order.getTotalWeight().getGrams() <= 10000;
}
