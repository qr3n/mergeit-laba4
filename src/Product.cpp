#include "Product.h"

#include <ostream>
#include "Warehouse.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

long long Product::nextId_ = 1;

Product::Product(const int id, const std::string& name, const Price& price, const Quantity& quantity,
                 const Weight& weight, const std::string& category)
    : id_(id), name_(name), price_(price), quantity_(quantity),
      type_(ProductType::getType(category, weight)) {
    if (name.empty()) {
        throw std::invalid_argument("Product name is required");
    }
    if (id <= 0) {
        throw std::invalid_argument("Product ID must be positive");
    }

    nextId_ = std::max(nextId_, static_cast<long long>(id) + 1);
}

Product::Product(const Product& other)
    : id_(other.id_), name_(other.name_), price_(other.price_), quantity_(other.quantity_),
      type_(other.type_) {}

int Product::getId() const noexcept {
    return id_;
}

const std::string& Product::getName() const noexcept {
    return name_;
}

const Price& Product::getPrice() const noexcept {
    return price_;
}

const Quantity& Product::getQuantity() const noexcept {
    return quantity_;
}

const Weight& Product::getWeight() const noexcept {
    return type_->unitWeight;
}

const std::string& Product::getCategory() const noexcept {
    return type_->category;
}

void Product::transferTo(Warehouse& other) {
    if (warehouse_ == nullptr) {
        throw std::logic_error("Product does not belong to a warehouse");
    }

    warehouse_->transferProduct(*this, other);
}

int Product::getReserved() const noexcept {
    return reserved_;
}

int Product::getAvailable() const noexcept {
    return quantity_.getValue() - reserved_;
}

void Product::changeQuantity(int delta) {
    if (delta < -getAvailable()) {
        throw std::invalid_argument("Stock adjustment exceeds available quantity");
    }
    quantity_.change(delta);
}

void Product::reserve(int quantity) noexcept {
    reserved_ += quantity;
}

void Product::release(int quantity) noexcept {
    reserved_ -= quantity;
}

void Product::ship(int quantity) noexcept {
    release(quantity);
    quantity_.change(-quantity);
}

void Product::setPrice(const Price& price) noexcept {
    price_ = price;
}

int Product::generateId() {
    if (nextId_ > std::numeric_limits<int>::max()) {
        throw std::overflow_error("No product IDs available");
    }

    return static_cast<int>(nextId_++);
}

std::ostream& operator<<(std::ostream& output, const Product& value) {
    return output << '#' << value.getId() << ' ' << value.getName() << " | price "
                  << value.getPrice() << " RUB | quantity " << value.getQuantity().getValue()
                  << " | weight " << value.getWeight() << " kg";
}
