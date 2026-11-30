#ifndef SHOP_ORDERMEDIATOR_H
#define SHOP_ORDERMEDIATOR_H

#include "Inventory.h"
#include "OrderManager.h"
#include "ShopSettings.h"

class OrderMediator {
public:
    struct RequestedItem {
        int id = 0;
        Quantity quantity;
    };

    struct Request {
        std::string warehouse;
        std::string customer;
        std::string region;
        std::string delivery;
        std::vector<std::string> promotions;
        std::vector<RequestedItem> items;
    };

    OrderMediator(Inventory& inventory, OrderManager& orders, const ShopSettings& settings);

    [[nodiscard]] const Order& createOrder(const Request& request);
    void confirmPayment(int id);
    void cancelOrder(int id);
    void shipOrder(int id);
    void confirmDelivery(int id);

private:
    struct Reservation {
        std::reference_wrapper<Product> product;
        int quantity;
    };

    [[nodiscard]] std::vector<Reservation> getReservations(const Order& order) const;

    Inventory& inventory_;
    OrderManager& orders_;
    const ShopSettings& settings_;
};

#endif
