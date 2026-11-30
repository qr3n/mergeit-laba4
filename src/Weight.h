#ifndef LABASHOP_WEIGHT_H
#define LABASHOP_WEIGHT_H

#include <cstdint>
#include <iosfwd>

class Weight {
public:
    explicit Weight(double value = 0);

    [[nodiscard]] double getValue() const noexcept;
    void setValue(double value);
    [[nodiscard]] std::int64_t getGrams() const noexcept;
    [[nodiscard]] static Weight fromGrams(std::int64_t grams);

    [[nodiscard]] Weight operator+(Weight other) const;
    [[nodiscard]] Weight operator*(unsigned count) const;

private:
    std::int64_t grams_ = 0;
};

std::ostream& operator<<(std::ostream& stream, Weight weight);

#endif
