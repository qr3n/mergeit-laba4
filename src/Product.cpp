#include "Product.h"

#include <cmath>
#include <limits>
#include <ostream>
#include <stdexcept>

Product::Product(int id, const std::shared_ptr<const ProductType>& type, int quantity)
    : Product(id, type, quantity, type ? type->basePrice : 0) {}

Product::Product(int id, std::shared_ptr<const ProductType> type, int quantity, double price)
    : id_(id), quantity_(quantity), type_(std::move(type)), currentPrice_(price) {
    if (!type_ || quantity <= 0 || !std::isfinite(price) || price < 0) {
        throw std::invalid_argument("Invalid product");
    }
}

int Product::getId() const noexcept {
    return id_;
}

const std::string& Product::getName() const noexcept {
    return type_->category;
}

int Product::getQuantity() const noexcept {
    return quantity_;
}

double Product::getPrice() const noexcept {
    return currentPrice_;
}

double Product::getWeight() const noexcept {
    return quantity_ * type_->baseWeight;
}

double Product::getTotalPrice() const noexcept {
    return quantity_ * currentPrice_;
}

Product Product::withQuantity(int quantity) const {
    return Product(id_, type_, quantity, currentPrice_);
}

void Product::changeQuantity(int delta) {
    const auto quantity = static_cast<long long>(quantity_) + delta;
    if (quantity <= 0 || quantity > std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Invalid quantity");
    }
    quantity_ = static_cast<int>(quantity);
}

void Product::setPrice(double price) {
    if (!std::isfinite(price) || price < 0) {
        throw std::invalid_argument("Invalid price");
    }
    currentPrice_ = price;
}

std::ostream& operator<<(std::ostream& output, const Product& product) {
    return output << '#' << product.getId() << ' ' << product.getName() << " | price "
                  << product.getPrice() << " RUB | quantity " << product.getQuantity()
                  << " | weight " << product.getWeight() << " kg";
}
