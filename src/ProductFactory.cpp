#include "ProductFactory.h"

#include "Clothing.h"
#include "Electronics.h"
#include "Food.h"

std::unique_ptr<Product> ProductFactory::createProduct(const std::string& name, Price::Value price,
                                                       int quantity, double weight) const {
    return createProduct(name, Price(price), Quantity(quantity), Weight(weight));
}

std::unique_ptr<Product> ProductFactory::createProduct(int id, const std::string& name, Price::Value price,
                                                       int quantity, double weight) const {
    return buildProduct(id, name, Price(price), Quantity(quantity), Weight(weight));
}

std::unique_ptr<Product> ProductFactory::createProduct(const std::string& name, Price price,
                                                       Quantity quantity, Weight weight) const {
    return buildProduct(Product::generateId(), name, price, quantity, weight);
}

std::unique_ptr<Product> SmartphoneFactory::buildProduct(int id, const std::string& name, Price price,
                                                         Quantity quantity, Weight weight) const {
    return std::make_unique<Smartphone>(id, name, price, quantity, weight);
}

std::unique_ptr<Product> LaptopFactory::buildProduct(int id, const std::string& name, Price price,
                                                     Quantity quantity, Weight weight) const {
    return std::make_unique<Laptop>(id, name, price, quantity, weight);
}

std::unique_ptr<Product> TShirtFactory::buildProduct(int id, const std::string& name, Price price,
                                                     Quantity quantity, Weight weight) const {
    return std::make_unique<TShirt>(id, name, price, quantity, weight);
}

std::unique_ptr<Product> JacketFactory::buildProduct(int id, const std::string& name, Price price,
                                                     Quantity quantity, Weight weight) const {
    return std::make_unique<Jacket>(id, name, price, quantity, weight);
}

std::unique_ptr<Product> MilkFactory::buildProduct(int id, const std::string& name, Price price,
                                                   Quantity quantity, Weight weight) const {
    return std::make_unique<Milk>(id, name, price, quantity, weight);
}

std::unique_ptr<Product> BreadFactory::buildProduct(int id, const std::string& name, Price price,
                                                    Quantity quantity, Weight weight) const {
    return std::make_unique<Bread>(id, name, price, quantity, weight);
}
