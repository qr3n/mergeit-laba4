#include "GiftDiscount.h"

#include "Order.h"

void GiftDiscount::apply(Order& order) const {
    order.addItem(OrderLine::giftMug());
}
