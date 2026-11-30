#ifndef ORDERS_ORDERMANAGER_H
#define ORDERS_ORDERMANAGER_H

#include "Order.h"

#include <functional>
#include <map>

class ILogger;

class OrderManager final : public IObserver {
public:
    using TimePoint = Order::TimePoint;

    struct Limits {
        std::size_t perCustomer = 5;
        std::size_t total = 100;
    };

    struct Options {
        std::string region = "local";
        std::string warehouse = "main";
        std::string deliveryName;
        std::shared_ptr<const Delivery> delivery;
        std::vector<std::pair<std::string, std::reference_wrapper<const Discount>>> promotions;
    };

    OrderManager() = default;
    explicit OrderManager(Limits limits, ILogger* logger = nullptr);
    ~OrderManager() override = default;
    OrderManager(OrderManager&&) = delete;
    OrderManager& operator=(OrderManager&&) = delete;
    OrderManager(const OrderManager&) = delete;
    OrderManager& operator=(const OrderManager&) = delete;

    Order& createOrder(const std::string& customer, const std::vector<OrderLine>& items);
    Order& createOrder(const std::string& customer, const std::vector<OrderLine>& items,
                       const Options& options);
    void updateStatus(int orderId, OrderStatus status);
    [[nodiscard]] const Order& getOrder(int id) const;
    [[nodiscard]] const std::map<int, Order>& getOrders() const noexcept;
    [[nodiscard]] Limits getLimits() const noexcept;
    [[nodiscard]] Price getTurnover() const;
    [[nodiscard]] Price getTurnover(TimePoint from, TimePoint until) const;
    [[nodiscard]] Price getBonusBalance(const std::string& customer) const;
    [[nodiscard]] std::size_t getCustomerCount() const noexcept;
    [[nodiscard]] std::size_t getActiveCount() const noexcept;
    [[nodiscard]] std::size_t getPaymentCount() const noexcept;
    [[nodiscard]] std::size_t getRefundCount() const noexcept;

private:
    void validatePayment(Price amount) const override;
    void onOrderEvent(const OrderEvent& event) noexcept override;
    [[nodiscard]] Order& findOrder(int id);

    Limits limits_;
    ILogger* logger_ = nullptr;
    std::size_t active_ = 0;
    std::size_t payments_ = 0;
    std::size_t refunds_ = 0;
    std::map<int, Order> orders_;
    std::map<std::string, std::size_t> customers_;
};

#endif
