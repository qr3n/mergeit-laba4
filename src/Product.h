#ifndef ORDERS_PRODUCT_H
#define ORDERS_PRODUCT_H

#include "ProductType.h"

#include <iosfwd>

class Product {
public:
    Product(int id, const std::shared_ptr<const ProductType>& type, int quantity);
    Product(int id, std::shared_ptr<const ProductType> type, int quantity, double price);

    [[nodiscard]] int getId() const noexcept;
    [[nodiscard]] const std::string& getName() const noexcept;
    [[nodiscard]] int getQuantity() const noexcept;
    [[nodiscard]] double getPrice() const noexcept;
    [[nodiscard]] double getWeight() const noexcept;
    [[nodiscard]] double getTotalPrice() const noexcept;
    [[nodiscard]] Product withQuantity(int quantity) const;
    void changeQuantity(int delta);
    void setPrice(double price);

private:
    int id_;
    int quantity_;
    std::shared_ptr<const ProductType> type_;
    double currentPrice_;
};

std::ostream& operator<<(std::ostream& output, const Product& product);

#endif
