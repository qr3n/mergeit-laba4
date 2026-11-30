#ifndef SHOP_SHOPFACADE_H
#define SHOP_SHOPFACADE_H

#include "OrderMediator.h"
#include "LoggingProxy.h"
#include "ErrorHandler.h"
#include "PriceManager.h"

class ShopFacade {
public:
    explicit ShopFacade(OrderManager::Limits limits = {}, std::string actor = "guest");
    void logCommand(std::string_view command) const noexcept;
    void reportError(std::string_view command, std::string_view message) const noexcept;
    void setLogger(std::string_view type, const std::string& path);
    void setLogFormat(std::string_view type);
    void logWarehouse(const std::string& name) const;
    ShopFacade(const ShopFacade&) = delete;
    ShopFacade(ShopFacade&&) = delete;
    ShopFacade& operator=(const ShopFacade&) = delete;
    ShopFacade& operator=(ShopFacade&&) = delete;
    ~ShopFacade() = default;

    int addProduct(const Inventory::NewProduct& data);
    void setPrice(const std::string& warehouse, int id, Price price);
    void changeQuantity(const std::string& warehouse, int id, int delta);
    void moveProduct(const std::string& source, int id, const std::string& destination);
    void removeProduct(const std::string& warehouse, int id);

    [[nodiscard]] const Order& createOrder(const OrderMediator::Request& request);
    void confirmPayment(int id);
    void cancelOrder(int id);
    void shipOrder(int id);
    void confirmDelivery(int id);

    [[nodiscard]] const Inventory::Warehouses& getWarehouses() const noexcept;
    [[nodiscard]] const Warehouse& getWarehouse(const std::string& name) const;
    [[nodiscard]] const std::map<int, Order>& getOrders() const noexcept;
    [[nodiscard]] const Order& getOrder(int id) const;
    [[nodiscard]] std::vector<ShopSettings::DeliveryOption> getDeliveries() const;
    [[nodiscard]] std::vector<std::string> getPromotions() const;
    [[nodiscard]] static const Inventory::Factories& getFactories();
    [[nodiscard]] OrderManager::Limits getOrderLimits() const noexcept;

    struct Statistics {
        Price turnover;
        std::size_t customers = 0;
        std::size_t active = 0;
        std::size_t payments = 0;
        std::size_t refunds = 0;
    };

    [[nodiscard]] Statistics getStatistics() const;
    [[nodiscard]] Price getBonusBalance(const std::string& customer) const;
    void setDeliveryEnabled(const std::string& name, bool enabled);

private:
    std::shared_ptr<LoggingProxy> logger_;
    ErrorHandler errors_;
    PriceManager prices_;
    std::string actor_;
    Inventory inventory_;
    OrderManager orders_;
    ShopSettings settings_;
    OrderMediator mediator_;
};

#endif
