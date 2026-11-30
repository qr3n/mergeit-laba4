#include "Inventory.h"

#include <stdexcept>
#include <utility>

const Inventory::Factories& Inventory::getFactories() {
    static const SmartphoneFactory smartphone;
    static const LaptopFactory laptop;
    static const TShirtFactory tshirt;
    static const JacketFactory jacket;
    static const MilkFactory milk;
    static const BreadFactory bread;
    static const Factories factories{
        {"smartphone", std::cref(smartphone)}, {"laptop", std::cref(laptop)}, {"tshirt", std::cref(tshirt)},
        {"jacket", std::cref(jacket)},         {"milk", std::cref(milk)},     {"bread", std::cref(bread)}};
    return factories;
}

const Inventory::Warehouses& Inventory::getWarehouses() const noexcept {
    return warehouses_;
}

const Warehouse& Inventory::getWarehouse(const std::string& name) const {
    const auto warehouse = warehouses_.find(name);
    if (warehouse == warehouses_.end()) {
        throw std::out_of_range("Unknown warehouse " + name);
    }
    return warehouse->second;
}

Warehouse& Inventory::findWarehouse(const std::string& name) {
    return const_cast<Warehouse&>(getWarehouse(name));
}

Product& Inventory::getProduct(const std::string& warehouse, int id) {
    auto* const product = findWarehouse(warehouse).findById(id);
    if (product == nullptr) {
        throw std::out_of_range("Unknown product ID " + std::to_string(id) + " in " + warehouse);
    }
    return *product;
}

int Inventory::addProduct(const NewProduct& data) {
    auto& warehouse = findWarehouse(data.warehouse);
    if (warehouse.isFull()) {
        throw std::length_error("Warehouse is full");
    }
    const auto& factories = getFactories();
    const auto factory = factories.find(data.factory);
    if (factory == factories.end()) {
        throw std::invalid_argument("Unknown factory " + data.factory);
    }
    auto product = factory->second.get().createProduct(data.name, data.price, data.quantity, data.weight);
    const int id = product->getId();
    warehouse.addProduct(std::move(product));
    return id;
}

void Inventory::removeProduct(const std::string& warehouse, int id) {
    if (!findWarehouse(warehouse).removeById(id)) {
        throw std::out_of_range("Unknown product ID " + std::to_string(id) + " in " + warehouse);
    }
}

void Inventory::transferProduct(const std::string& source, int id, const std::string& destination) {
    auto& product = getProduct(source, id);
    product.transferTo(findWarehouse(destination));
}
