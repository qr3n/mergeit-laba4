#ifndef SHOP_INVENTORY_H
#define SHOP_INVENTORY_H

#include "ProductFactory.h"
#include "Warehouse.h"

#include <functional>
#include <map>

class Inventory {
public:
    struct NewProduct {
        std::string warehouse;
        std::string factory;
        std::string name;
        Price price;
        Quantity quantity;
        Weight weight;
    };

    using Factories = std::map<std::string, std::reference_wrapper<const ProductFactory>>;
    using Warehouses = std::map<std::string, Warehouse>;

    [[nodiscard]] static const Factories& getFactories();
    [[nodiscard]] const Warehouses& getWarehouses() const noexcept;
    [[nodiscard]] const Warehouse& getWarehouse(const std::string& name) const;
    [[nodiscard]] Product& getProduct(const std::string& warehouse, int id);

    int addProduct(const NewProduct& data);
    void removeProduct(const std::string& warehouse, int id);
    void transferProduct(const std::string& source, int id, const std::string& destination);

private:
    [[nodiscard]] Warehouse& findWarehouse(const std::string& name);

    Warehouses warehouses_{{"main", Warehouse(100)}, {"branch", Warehouse(100)}};
};

#endif
