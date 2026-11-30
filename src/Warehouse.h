#ifndef SHOP_WAREHOUSE_H
#define SHOP_WAREHOUSE_H

#include "Product.h"

#include <cstdint>
#include <iosfwd>
#include <map>

class ILogger;
class Order;

enum class StockRemoval : std::uint8_t {
    Shipment,
    WriteOff
};

class Warehouse {
public:
    Warehouse(const std::string& name, ILogger& logger);

    void addProduct(const Product& product, int quantity);
    void removeProduct(const Product& product, int quantity, StockRemoval reason);
    void moveProduct(Warehouse& destination, const Product& product, int quantity);
    [[nodiscard]] Product prepareOrderItem(const Product& product, int quantity) const;
    void reserveOrder(const Order& order);
    void releaseOrder(const Order& order);
    void shipOrder(const Order& order);
    [[nodiscard]] int getAvailable(int productId) const;

    friend std::ostream& operator<<(std::ostream& output, const Warehouse& warehouse);

private:
    struct Stock {
        std::string name;
        int total = 0;
        int reserved = 0;
    };

    void requireAvailable(const Product& product, int quantity) const;
    void receive(const Product& product, int quantity);
    void finishReservation(const Order& order, bool shipped);

    std::string name_;
    ILogger& logger_;
    std::map<int, Stock> stock_;
};

#endif
