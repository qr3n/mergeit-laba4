#include "Price.h"

#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>

namespace {
constexpr Price::Value kopecksPerRuble = 100;
}

Price::Price(Value value) {
    setValue(value);
}

Price::Value Price::getValue() const noexcept {
    return value_;
}

void Price::setValue(Value value) {
    if (value < 0) {
        throw std::invalid_argument("Price cannot be negative");
    }
    value_ = value;
}

Price Price::operator+(Price other) const {
    if (other.value_ > std::numeric_limits<Value>::max() - value_) {
        throw std::overflow_error("Price is too large");
    }
    return Price(value_ + other.value_);
}

Price Price::operator*(unsigned count) const {
    if (count != 0 && value_ > std::numeric_limits<Value>::max() / count) {
        throw std::overflow_error("Price is too large");
    }
    return Price(value_ * count);
}

Price Price::percentage(unsigned rate) const {
    if (rate > 100) {
        throw std::invalid_argument("Percentage exceeds 100");
    }
    const auto whole = (value_ / 100) * rate;
    const auto fraction = ((value_ % 100) * rate + 50) / 100;
    return Price(whole + fraction);
}

std::ostream& operator<<(std::ostream& stream, Price price) {
    const auto value = price.getValue();
    const auto remainder = value % kopecksPerRuble;
    return stream << std::to_string(value / kopecksPerRuble) << '.' << (remainder < 10 ? "0" : "")
                  << std::to_string(remainder);
}
