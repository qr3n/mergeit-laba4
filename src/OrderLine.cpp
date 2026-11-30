#include "OrderLine.h"

#include <stdexcept>

OrderLine::OrderLine(int id, const std::string& name, Quantity quantity, Price price, Weight weight)
    : id_(id), name_(name), quantity_(quantity), unitPrice_(price), unitWeight_(weight) {
    if (quantity_.getValue() == 0) {
        throw std::invalid_argument("Order line quantity must be positive");
    }
}

OrderLine::OrderLine(const Product& product, Quantity quantity)
    : OrderLine(product.getId(), product.getName(), quantity, product.getPrice(), product.getWeight()) {}

OrderLine OrderLine::giftMug() {
    return OrderLine(0, "Gift mug", Quantity(1), Price(), Weight::fromGrams(300));
}

int OrderLine::getId() const noexcept {
    return id_;
}

bool OrderLine::isGift() const noexcept {
    return id_ == 0;
}

const std::string& OrderLine::getName() const noexcept {
    return name_;
}

const Quantity& OrderLine::getQuantity() const noexcept {
    return quantity_;
}

const Price& OrderLine::getUnitPrice() const noexcept {
    return unitPrice_;
}

Price OrderLine::getTotalPrice() const {
    return unitPrice_ * static_cast<unsigned>(quantity_.getValue());
}

Weight OrderLine::getTotalWeight() const {
    return unitWeight_ * static_cast<unsigned>(quantity_.getValue());
}
