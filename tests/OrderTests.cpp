#include "ProductFactory.h"
#include "CashbackDiscount.h"
#include "CourierDelivery.h"
#include "DeliveryProxy.h"
#include "FreeDeliveryDiscount.h"
#include "GiftDiscount.h"
#include "OrderManager.h"
#include "PercentDiscount.h"
#include "PickupDelivery.h"
#include "PostDelivery.h"

#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
void check(bool condition, const char* const message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <class Exception, class Action> void expectFailure(Action action) {
    try {
        action();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("Expected operation to fail");
}

class CountingDelivery final : public Delivery {
public:
    mutable int quotes = 0;

    Price getCost(const Order& order) const override {
        ++quotes;
        return Price(order.getTotalWeight().getGrams() / 10);
    }

    std::string getEstimatedTime() const override {
        return "today";
    }

    bool isAvailable(const Order& order) const override {
        return order.getTotalWeight().getGrams() <= 10000;
    }
};

class Listener final : public IObserver {
public:
    std::vector<OrderEvent> events;

    void onOrderEvent(const OrderEvent& event) override {
        events.push_back(event);
    }
};

OrderLine book(int id, int count, Price::Value price = 50000) {
    const auto product = BreadFactory().createProduct(id, "Book", price, count, 1);
    return OrderLine(*product, Quantity(count));
}

void testShipping() {
    const auto type = ProductType::getType("Parcel", Weight(1));
    check(type == ProductType::getType("Parcel", Weight(1)) &&
              type != ProductType::getType("Parcel", Weight(2)),
          "Catalog must share matching flyweights");
    Order order(1, "A");
    const auto rate = std::make_shared<CountingDelivery>();
    auto proxy = std::make_shared<DeliveryProxy>(rate, Weight(9), std::set<std::string>{"local"});
    order + book(1, 8, 10000);
    proxy << order;
    check(order.getTotalPrice().getValue() == 80800 && proxy->getCost(order).getValue() == 800 &&
              rate->quotes == 1,
          "Cache hit");
    order + book(2, 1, 10000);
    check(proxy->getCost(order).getValue() == 900 && rate->quotes == 2, "Weight changed");
    expectFailure<std::domain_error>([&] { order + book(3, 1, 10000); });
    check(order.getTotalWeight().getGrams() == 9000, "Rejected item must roll back");
    Order remote(2, "A", "remote");
    expectFailure<std::domain_error>([&] { proxy << remote; });
    proxy->setEnabled(false);
    expectFailure<std::domain_error>([&] { static_cast<void>(proxy->getCost(order)); });
    check(rate->quotes == 2, "Unavailable proxy must reject a cached quote");
    proxy->setEnabled(true);
    check(proxy->getCost(order).getValue() == 900 && rate->quotes == 3, "Configuration clears tariff cache");
    order - 2;
    std::make_shared<PickupDelivery>() << order;
    order + book(2, 12, 10000);
    check(CourierDelivery{}.isAvailable(order) && !PostDelivery{}.isAvailable(order), "Carrier limits");
    order + book(3, 1, 10000);
    check(!CourierDelivery{}.isAvailable(order) && order.getTotalPrice().getValue() == 210000,
          "Pickup capacity");
}

void testCarrierBoundaries() {
    Order order(1, "Anna");
    const CourierDelivery courier;
    const PostDelivery post;
    const PickupDelivery pickup;

    order + book(1, 10, 10000);
    check(post.isAvailable(order) && post.getCost(order).getValue() == 20000, "Post accepts 10 kg");
    check(post.getEstimatedTime() == "5-10 days", "Post delivery time");
    order + book(2, 10, 10000);
    check(courier.isAvailable(order) && courier.getCost(order).getValue() == 50000, "Courier accepts 20 kg");
    check(courier.getEstimatedTime() == "1-2 days", "Courier delivery time");
    check(!post.isAvailable(order), "Post rejects overweight order");
    order + book(3, 1, 10000);
    check(!courier.isAvailable(order), "Courier rejects overweight order");
    check(pickup.isAvailable(order) && pickup.getCost(order).getValue() == 0, "Unlimited pickup");
    check(pickup.getEstimatedTime() == "1-3 days", "Pickup time");
}

void testPromotionsAndPayment() {
    OrderManager manager;
    const auto product = BreadFactory().createProduct(1, "Book", 50000, 1, 1);
    auto& order = manager.createOrder("Anna", {OrderLine(*product, Quantity(1))});
    product->changeQuantity(2);
    product->setPrice(Price(90000));
    check(order.getTotalPrice().getValue() == 50000, "Input product is an independent copy");

    const auto carrier = std::make_shared<CountingDelivery>();
    carrier << order;
    order + PercentDiscount{};
    check(order.getTotalPrice().getValue() == 45090, "Percent includes shipping");
    order + GiftDiscount{};
    check(order.getItems().size() == 2 && order.getItems().back().getTotalPrice().getValue() == 0,
          "Gift has a unique ID and zero price");
    order + CashbackDiscount{};
    check(manager.getBonusBalance("Anna").getValue() == 0, "Cashback awaits payment");
    order.setStatus(OrderStatus::Paid);
    const int quotes = carrier->quotes;
    check(order.getTotalPrice().getValue() == 45117 && manager.getTurnover().getValue() == 45117,
          "Paid total");
    check(manager.getBonusBalance("Anna").getValue() == 2256 && carrier->quotes == quotes, "Frozen payment");
}

void testLifecycle() {
    OrderManager manager(OrderManager::Limits{1, 2});
    auto& order = manager.createOrder("Anna", {book(1, 1)});
    expectFailure<std::domain_error>([&] { manager.createOrder("Anna", {}); });
    auto& other = manager.createOrder("Boris", {});
    expectFailure<std::domain_error>([&] { manager.createOrder("Chris", {}); });
    other.setStatus(OrderStatus::Cancelled);
    manager.createOrder("Boris", {});
    std::make_shared<PostDelivery>() << order;
    check(order.getTotalPrice().getValue() == 70000, "Post rate");
    order + PercentDiscount{} + GiftDiscount{} + FreeDeliveryDiscount{} + CashbackDiscount{};
    check(order.getTotalPrice().getValue() == 45000 && order.getItems().size() == 2, "Combined discounts");

    check((order * 3).getValue() == 135000, "Quote for three identical orders");

    Listener listener;
    order.subscribe(&listener);
    order.subscribe(&listener);
    manager.updateStatus(order.getId(), OrderStatus::Paid);
    order.unsubscribe(&listener);
    expectFailure<std::logic_error>([&] { order.setStatus(OrderStatus::Paid); });
    expectFailure<std::logic_error>([&] { order - 1; });
    order.setStatus(OrderStatus::Shipped);
    order.setStatus(OrderStatus::Delivered);
    check(listener.events.size() == 1 && listener.events.front().oldStatus == OrderStatus::Pending,
          "Observer subscription");
    const auto paid = listener.events.front().timestamp;
    check(manager.getTurnover(paid, paid + std::chrono::seconds(1)).getValue() == 45000 &&
              manager.getTurnover(paid, paid).getValue() == 0,
          "Payment period");
    check(manager.getTurnover().getValue() == 45000 && manager.getBonusBalance("Anna").getValue() == 2250,
          "Payment accounting");
    check(manager.getCustomerCount() == 2 && manager.getActiveCount() == 1, "Customer statistics");
    std::ostringstream output;
    output << order;
    check(output.str().find("delivered") != std::string::npos, "Order output");
}
}

int main() {
    try {
        testCarrierBoundaries();
        testShipping();
        testPromotionsAndPayment();
        testLifecycle();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
