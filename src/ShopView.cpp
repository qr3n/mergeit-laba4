#include "ShopView.h"

#include <limits>
#include <ostream>

void ShopView::showProducts(const ShopFacade& shop, const std::optional<std::string>& warehouse,
                            std::ostream& output) {
    if (warehouse) {
        showWarehouse(*warehouse, shop.getWarehouse(*warehouse), output);
        return;
    }
    for (const auto& [name, storage] : shop.getWarehouses()) {
        showWarehouse(name, storage, output);
    }
}

void ShopView::showWarehouse(const std::string& name, const Warehouse& warehouse, std::ostream& output) {
    output << "Warehouse " << name << " (" << warehouse.getSize() << '/' << warehouse.getMaxSize() << ")\n";
    for (const auto& product : warehouse) {
        output << "  #" << product.getId() << ' ' << product.getName() << " [" << product.getCategory()
               << "] | " << product.getPrice() << " RUB/unit | " << product.getWeight()
               << " kg/unit | physical " << product.getQuantity().getValue() << " | reserved "
               << product.getReserved() << " | available " << product.getAvailable() << '\n';
    }
}

void ShopView::showOrder(const Order& order, std::ostream& output) {
    output << "Order " << order << "\n  " << order.getWarehouse() << " -> " << order.getRegion();
    if (const auto* const delivery = order.getDelivery()) {
        output << " via " << order.getDeliveryName() << " (" << delivery->getEstimatedTime() << ')';
    }
    output << "\n  Promotions:";
    if (order.getPromotionNames().empty()) {
        output << " none";
    }
    for (const auto& name : order.getPromotionNames()) {
        output << ' ' << name;
    }
    output << "\n  Cashback: " << order.getCashback() << " RUB\n";
    for (const auto& item : order.getItems()) {
        output << "  ";
        if (item.isGift()) {
            output << "[gift]";
        } else {
            output << '#' << item.getId();
        }
        output << ' ' << item.getName() << " x " << item.getQuantity().getValue() << " | "
               << item.getUnitPrice() << " RUB/unit | " << item.getTotalPrice() << " RUB | "
               << item.getTotalWeight() << " kg\n";
    }
}

void ShopView::showOrders(const ShopFacade& shop, std::optional<int> id, std::ostream& output) {
    if (id) {
        showOrder(shop.getOrder(*id), output);
        return;
    }
    if (shop.getOrders().empty()) {
        output << "No orders\n";
    }
    for (const auto& entry : shop.getOrders()) {
        showOrder(entry.second, output);
    }
}

void ShopView::showStatistics(const ShopFacade& shop, const std::optional<std::string>& customer,
                              std::ostream& output) {
    const auto statistics = shop.getStatistics();
    const auto balance = customer ? shop.getBonusBalance(*customer) : Price();
    output << "Net turnover: " << statistics.turnover << " RUB\n"
           << "Customers: " << statistics.customers << " | Active: " << statistics.active
           << " | Payments: " << statistics.payments << " | Refunds: " << statistics.refunds << '\n';
    if (customer) {
        output << "Cashback balance for " << *customer << ": " << balance << " RUB\n";
    }
}

void ShopView::showSettings(const ShopFacade& shop, std::ostream& output) {
    output << "Warehouses:";
    for (const auto& [name, warehouse] : shop.getWarehouses()) {
        output << ' ' << name << " (" << warehouse.getMaxSize() << " positions)";
    }
    output << "\nFactories:";
    for (const auto& factory : ShopFacade::getFactories()) {
        output << ' ' << factory.first;
    }
    output << "\nPromotions:";
    for (const auto& promotion : shop.getPromotions()) {
        output << ' ' << promotion;
    }
    output << "\nDelivery:\n";
    for (const auto& [name, proxy] : shop.getDeliveries()) {
        output << "  " << name << " (" << (proxy->isEnabled() ? "on" : "off") << ") | "
               << proxy->getEstimatedTime();
        if (proxy->getMaxWeight().getGrams() != std::numeric_limits<std::int64_t>::max()) {
            output << " | up to " << proxy->getMaxWeight() << " kg";
        }
        output << " | regions:";
        for (const auto& region : proxy->getRegions()) {
            output << ' ' << region;
        }
        output << '\n';
    }
    const auto limits = shop.getOrderLimits();
    output << "Active order limits: " << limits.perCustomer << " per customer, " << limits.total
           << " in total\n";
}
