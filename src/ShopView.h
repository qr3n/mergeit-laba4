#ifndef SHOP_SHOPVIEW_H
#define SHOP_SHOPVIEW_H

#include "ShopFacade.h"

class ShopView {
public:
    static void showProducts(const ShopFacade& shop, const std::optional<std::string>& warehouse,
                             std::ostream& output);
    static void showOrders(const ShopFacade& shop, std::optional<int> id, std::ostream& output);
    static void showOrder(const Order& order, std::ostream& output);
    static void showStatistics(const ShopFacade& shop, const std::optional<std::string>& customer,
                               std::ostream& output);
    static void showSettings(const ShopFacade& shop, std::ostream& output);

private:
    static void showWarehouse(const std::string& name, const Warehouse& warehouse, std::ostream& output);
};

#endif
