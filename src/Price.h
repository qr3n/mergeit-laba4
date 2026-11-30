#ifndef LABASHOP_PRICE_H
#define LABASHOP_PRICE_H

#include <cstdint>
#include <iosfwd>

class Price {
public:
    using Value = std::int64_t;

    explicit Price(Value value = 0);

    [[nodiscard]] Value getValue() const noexcept;
    void setValue(Value value);

    [[nodiscard]] Price operator+(Price other) const;
    [[nodiscard]] Price operator*(unsigned count) const;
    [[nodiscard]] Price percentage(unsigned rate) const;

private:
    Value value_ = 0;
};

std::ostream& operator<<(std::ostream& stream, Price price);

#endif
