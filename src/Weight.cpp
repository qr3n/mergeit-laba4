#include "Weight.h"

#include <cmath>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>

namespace {
constexpr std::int64_t gramsPerKilogram = 1000;
}

Weight::Weight(double value) {
    setValue(value);
}

double Weight::getValue() const noexcept {
    return static_cast<double>(grams_) / gramsPerKilogram;
}

void Weight::setValue(double value) {
    if (!std::isfinite(value) || value < 0) {
        throw std::invalid_argument("Weight must be finite and nonnegative");
    }
    const auto grams = std::round(static_cast<long double>(value) * gramsPerKilogram);
    if (grams >= std::ldexp(1.0L, std::numeric_limits<std::int64_t>::digits)) {
        throw std::overflow_error("Weight is too large");
    }
    grams_ = static_cast<std::int64_t>(grams);
}

std::int64_t Weight::getGrams() const noexcept {
    return grams_;
}

Weight Weight::fromGrams(std::int64_t grams) {
    if (grams < 0) {
        throw std::invalid_argument("Weight cannot be negative");
    }
    Weight weight;
    weight.grams_ = grams;
    return weight;
}

Weight Weight::operator+(Weight other) const {
    if (other.grams_ > std::numeric_limits<std::int64_t>::max() - grams_) {
        throw std::overflow_error("Weight is too large");
    }
    return fromGrams(grams_ + other.grams_);
}

Weight Weight::operator*(unsigned count) const {
    if (count != 0 && grams_ > std::numeric_limits<std::int64_t>::max() / count) {
        throw std::overflow_error("Weight is too large");
    }
    return fromGrams(grams_ * count);
}

std::ostream& operator<<(std::ostream& stream, Weight weight) {
    const auto grams = weight.getGrams();
    const auto fraction = std::to_string(grams % gramsPerKilogram);
    return stream << std::to_string(grams / gramsPerKilogram) << '.' << std::string(3 - fraction.size(), '0')
                  << fraction;
}
