#ifndef LABASHOP_PRODUCTFACTORY_H
#define LABASHOP_PRODUCTFACTORY_H

#include "Product.h"

#include <memory>
#include <string>

class ProductFactory {
public:
    virtual ~ProductFactory() = default;

    [[nodiscard]] std::unique_ptr<Product> createProduct(const std::string& name, Price::Value price,
                                                         int quantity, double weight) const;
    [[nodiscard]] std::unique_ptr<Product> createProduct(int id, const std::string& name, Price::Value price,
                                                         int quantity, double weight) const;
    [[nodiscard]] std::unique_ptr<Product> createProduct(const std::string& name, Price price,
                                                         Quantity quantity, Weight weight) const;

protected:
    [[nodiscard]] virtual std::unique_ptr<Product> buildProduct(int id, const std::string& name, Price price,
                                                                Quantity quantity, Weight weight) const = 0;

    ProductFactory() = default;
    ProductFactory(const ProductFactory& other) = default;
    ProductFactory& operator=(const ProductFactory& other) = default;
    ProductFactory(ProductFactory&& other) noexcept = default;
    ProductFactory& operator=(ProductFactory&& other) noexcept = default;
};

class SmartphoneFactory final : public ProductFactory {
private:
    [[nodiscard]] std::unique_ptr<Product> buildProduct(int id, const std::string& name, Price price,
                                                        Quantity quantity, Weight weight) const override;
};

class LaptopFactory final : public ProductFactory {
private:
    [[nodiscard]] std::unique_ptr<Product> buildProduct(int id, const std::string& name, Price price,
                                                        Quantity quantity, Weight weight) const override;
};

class TShirtFactory final : public ProductFactory {
private:
    [[nodiscard]] std::unique_ptr<Product> buildProduct(int id, const std::string& name, Price price,
                                                        Quantity quantity, Weight weight) const override;
};

class JacketFactory final : public ProductFactory {
private:
    [[nodiscard]] std::unique_ptr<Product> buildProduct(int id, const std::string& name, Price price,
                                                        Quantity quantity, Weight weight) const override;
};

class MilkFactory final : public ProductFactory {
private:
    [[nodiscard]] std::unique_ptr<Product> buildProduct(int id, const std::string& name, Price price,
                                                        Quantity quantity, Weight weight) const override;
};

class BreadFactory final : public ProductFactory {
private:
    [[nodiscard]] std::unique_ptr<Product> buildProduct(int id, const std::string& name, Price price,
                                                        Quantity quantity, Weight weight) const override;
};

#endif
