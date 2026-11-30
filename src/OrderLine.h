#ifndef ORDERS_ORDERLINE_H
#define ORDERS_ORDERLINE_H

#include "Product.h"

class OrderLine {
public:
    OrderLine(const Product& product, Quantity quantity);

    [[nodiscard]] static OrderLine giftMug();
    [[nodiscard]] int getId() const noexcept;
    [[nodiscard]] bool isGift() const noexcept;
    [[nodiscard]] const std::string& getName() const noexcept;
    [[nodiscard]] const Quantity& getQuantity() const noexcept;
    [[nodiscard]] const Price& getUnitPrice() const noexcept;
    [[nodiscard]] Price getTotalPrice() const;
    [[nodiscard]] Weight getTotalWeight() const;

private:
    OrderLine(int id, const std::string& name, Quantity quantity, Price price, Weight weight);

    int id_;
    std::string name_;
    Quantity quantity_;
    Price unitPrice_;
    Weight unitWeight_;
};

#endif
