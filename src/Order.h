#ifndef ORDERS_ORDER_H
#define ORDERS_ORDER_H

#include "Delivery.h"
#include "Discount.h"
#include "IObservable.h"
#include "OrderLine.h"

#include <iosfwd>
#include <optional>
#include <vector>

class Order final : public IObservable {
public:
    using TimePoint = std::chrono::system_clock::time_point;

    struct Payment {
        Price amount;
        Price cashback;
        TimePoint time;
    };

    Order(int id, const std::string& customer, const std::string& region = "local",
          const std::string& warehouse = "main");
    ~Order() override = default;
    Order(Order&&) = delete;
    Order& operator=(Order&&) = delete;
    Order(const Order&) = delete;
    Order& operator=(const Order&) = delete;

    [[nodiscard]] int getId() const noexcept;
    [[nodiscard]] const std::string& getCustomer() const noexcept;
    [[nodiscard]] const std::string& getRegion() const noexcept;
    [[nodiscard]] const std::string& getWarehouse() const noexcept;
    [[nodiscard]] const std::string& getDeliveryName() const noexcept;
    [[nodiscard]] const std::vector<std::string>& getPromotionNames() const noexcept;
    [[nodiscard]] const Delivery* getDelivery() const noexcept;
    [[nodiscard]] OrderStatus getStatus() const noexcept;
    [[nodiscard]] const std::vector<OrderLine>& getItems() const noexcept;
    [[nodiscard]] Weight getTotalWeight() const noexcept;
    [[nodiscard]] Price getTotalPrice() const;
    [[nodiscard]] Price getCashback() const;
    [[nodiscard]] const std::optional<Payment>& getPayment() const noexcept;

    void addItem(OrderLine item);
    void removeItem(int productId);
    void applyDiscount(const Discount& discount);
    void setDelivery(std::shared_ptr<const Delivery> delivery);
    void setStatus(OrderStatus status);
    void setPercentDiscount(unsigned percent);
    void setCashbackRate(unsigned percent);
    void waiveDeliveryFee();

    void subscribe(IObserver* observer) override;
    void unsubscribe(IObserver* observer) override;

    Order& operator+(const Discount& discount);
    Order& operator+(OrderLine item);
    Order& operator-(int productId);
    [[nodiscard]] Price operator*(unsigned copies) const;

private:
    friend class OrderManager;

    void confirmQuote(const std::string& deliveryName, std::vector<std::string> promotionNames);
    void requireEditable() const;
    void validatePayment(const std::vector<IObserver*>& subscribers, Price amount);
    void notify(const std::vector<IObserver*>& subscribers, const OrderEvent& event) noexcept;

    int id_;
    std::string customer_;
    std::string region_;
    std::string warehouse_;
    std::string deliveryName_;
    std::vector<std::string> promotionNames_;
    OrderStatus status_ = OrderStatus::Pending;
    std::vector<OrderLine> items_;
    Weight weight_;
    std::shared_ptr<const Delivery> delivery_;
    std::vector<IObserver*> observers_;
    struct Discounts {
        unsigned percent = 0;
        unsigned cashbackRate = 0;
        bool freeDelivery = false;
    };

    Discounts discounts_;
    std::optional<Price> quote_;
    std::optional<Payment> payment_;
    bool notifying_ = false;
};

std::ostream& operator<<(std::ostream& stream, const Order& order);

#endif
