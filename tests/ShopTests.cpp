#include "Console.h"
#include "ShopFacade.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {
void check(bool condition, const char* const message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <class Exception, class Action> void expectFailure(const Action& action) {
    try {
        action();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("Expected operation to fail");
}

int add(ShopFacade& shop, const std::string& name, int physical, Price price = Price(100000),
        Weight weight = Weight(1)) {
    return shop.addProduct({"main", "smartphone", name, price, Quantity(physical), weight});
}

const Product& stocked(const ShopFacade& shop, int id) {
    const auto* const product = shop.getWarehouse("main").findById(id);
    check(product != nullptr, "Expected a product on main warehouse");
    return *product;
}

OrderMediator::Request orderRequest(const std::string& name, int id, int count) {
    return {"main", name, "local", "courier", {"percent", "cashback"}, {{id, Quantity(count)}}};
}

void testOrderLifecycle() {
    ShopFacade shop;
    const int id = add(shop, "Phone", 3);
    const auto request = orderRequest("Anna", id, 2);
    const auto& order = shop.createOrder(request);
    check(order.getStatus() == OrderStatus::Pending && order.getTotalPrice().getValue() == 225000,
          "Order must start pending with the calculated price");
    check(stocked(shop, id).getQuantity().getValue() == 3 && stocked(shop, id).getAvailable() == 1 &&
              stocked(shop, id).getReserved() == 2,
          "Creation must reserve without shipping");
    check(shop.getStatistics().payments == 0 && shop.getStatistics().turnover.getValue() == 0,
          "Order creation must not register a payment");

    expectFailure<std::domain_error>([&] { static_cast<void>(shop.createOrder(request)); });
    expectFailure<std::logic_error>([&] { shop.shipOrder(order.getId()); });
    expectFailure<std::domain_error>([&] { shop.removeProduct("main", id); });
    expectFailure<std::domain_error>([&] { shop.moveProduct("main", id, "branch"); });
    expectFailure<std::invalid_argument>([&] { shop.changeQuantity("main", id, -2); });
    check(shop.getStatistics().active == 1 && stocked(shop, id).getAvailable() == 1,
          "Rejected operations must preserve the reserve");

    shop.setPrice("main", id, Price(200000));
    check(order.getTotalPrice().getValue() == 225000 &&
              order.getItems().front().getUnitPrice().getValue() == 100000,
          "Catalog changes must preserve the pending quote");
    shop.confirmPayment(order.getId());
    expectFailure<std::logic_error>([&] { shop.confirmPayment(order.getId()); });
    shop.setPrice("main", id, Price(300000));
    check(order.getTotalPrice().getValue() == 225000 && shop.getStatistics().turnover.getValue() == 225000 &&
              shop.getStatistics().payments == 1 && shop.getBonusBalance("Anna").getValue() == 11250,
          "Payment must use the reserved quote and register bonuses once");

    shop.setDeliveryEnabled("courier", false);
    expectFailure<std::domain_error>([&] { shop.shipOrder(order.getId()); });
    check(order.getStatus() == OrderStatus::Paid && stocked(shop, id).getAvailable() == 1 &&
              stocked(shop, id).getQuantity().getValue() == 3 && stocked(shop, id).getReserved() == 2,
          "Unavailable delivery must preserve paid order and stock");
    shop.setDeliveryEnabled("courier", true);
    shop.shipOrder(order.getId());
    expectFailure<std::logic_error>([&] { shop.shipOrder(order.getId()); });
    expectFailure<std::logic_error>([&] { shop.cancelOrder(order.getId()); });
    check(order.getStatus() == OrderStatus::Shipped && stocked(shop, id).getQuantity().getValue() == 1 &&
              stocked(shop, id).getReserved() == 0 && stocked(shop, id).getAvailable() == 1,
          "Shipment must consume the physical stock once");

    shop.moveProduct("main", id, "branch");
    check(shop.getWarehouse("main").isEmpty() && shop.getWarehouse("branch").findById(id) != nullptr,
          "Transfer must retain the original product ID");
    shop.removeProduct("branch", id);
    shop.confirmDelivery(order.getId());
    check(order.getStatus() == OrderStatus::Delivered && shop.getStatistics().active == 0 &&
              order.getTotalPrice().getValue() == 225000,
          "Delivery must close the order without a stock dependency");
}

void testFailedOrdersAndCancellation() {
    ShopFacade shop(OrderManager::Limits{1, 2});
    const int first = add(shop, "First", 3);
    const int second = add(shop, "Second", 1, Price(1500), Weight(10));
    const auto request = orderRequest("Anna", first, 2);
    const auto& original = shop.createOrder(request);
    auto other = orderRequest("Boris", first, 1);
    other.items.push_back({second, Quantity(2)});
    expectFailure<std::domain_error>([&] { static_cast<void>(shop.createOrder(other)); });
    other.items[1] = {std::numeric_limits<int>::max(), Quantity(1)};
    expectFailure<std::out_of_range>([&] { static_cast<void>(shop.createOrder(other)); });
    other.items[1] = {first, Quantity(1)};
    expectFailure<std::invalid_argument>([&] { static_cast<void>(shop.createOrder(other)); });
    other.items[1] = {second, Quantity(1)};
    other.delivery = "post";
    expectFailure<std::domain_error>([&] { static_cast<void>(shop.createOrder(other)); });
    check(stocked(shop, first).getAvailable() == 1 && stocked(shop, second).getAvailable() == 1 &&
              shop.getStatistics().active == 1 && shop.getStatistics().customers == 1 &&
              shop.getOrders().size() == 1,
          "Rejected multi-product order must leave all positions and statistics untouched");

    auto overLimit = orderRequest("Anna", first, 1);
    expectFailure<std::domain_error>([&] { static_cast<void>(shop.createOrder(overLimit)); });
    check(stocked(shop, first).getAvailable() == 1, "Customer limit rejection must leave stock unchanged");

    shop.cancelOrder(original.getId());
    expectFailure<std::logic_error>([&] { shop.cancelOrder(original.getId()); });
    check(stocked(shop, first).getAvailable() == 3 && shop.getStatistics().refunds == 0,
          "Pending cancellation releases one reserve without issuing a refund");

    other.delivery = "courier";
    other.promotions = {"free-delivery", "cashback", "gift"};
    const auto& paid = shop.createOrder(other);
    check(paid.getItems().size() == 3 && paid.getItems().back().isGift() &&
              paid.getTotalWeight().getGrams() == 11300 && paid.getTotalPrice().getValue() == 101500,
          "Strategies must combine on catalogue order lines");
    shop.confirmPayment(paid.getId());
    check(shop.getBonusBalance("Boris").getValue() == 5075, "Cashback must be recorded on payment");
    shop.cancelOrder(paid.getId());
    expectFailure<std::logic_error>([&] { shop.cancelOrder(paid.getId()); });
    const auto statistics = shop.getStatistics();
    check(paid.getStatus() == OrderStatus::Cancelled && stocked(shop, first).getAvailable() == 3 &&
              stocked(shop, second).getAvailable() == 1 && paid.getTotalPrice().getValue() == 101500,
          "Paid cancellation must release all stock and keep a receipt");
    check(statistics.active == 0 && statistics.payments == 1 && statistics.refunds == 1 &&
              statistics.customers == 2 && statistics.turnover.getValue() == 0 &&
              shop.getBonusBalance("Boris").getValue() == 0,
          "Refund must reverse turnover and cashback once");
}

void testOverflowDoesNotChangeState() {
    ShopFacade shop;
    const auto max = std::numeric_limits<Price::Value>::max();
    const int id = add(shop, "Expensive", 3, Price(max));
    auto request = orderRequest("Anna", id, 2);
    request.delivery = "pickup";
    request.promotions.clear();
    expectFailure<std::overflow_error>([&] { static_cast<void>(shop.createOrder(request)); });
    check(shop.getOrders().empty() && stocked(shop, id).getAvailable() == 3,
          "Quote overflow must not leave an order or reserve");

    request.items.front().quantity = Quantity(1);
    const int firstId = shop.createOrder(request).getId();
    const auto& second = shop.createOrder(request);
    shop.confirmPayment(firstId);
    expectFailure<std::overflow_error>([&] { shop.confirmPayment(second.getId()); });
    check(second.getStatus() == OrderStatus::Pending && shop.getStatistics().turnover.getValue() == max &&
              shop.getStatistics().payments == 1 && stocked(shop, id).getReserved() == 2,
          "Turnover overflow must leave order and payment statistics untouched");
    shop.cancelOrder(firstId);
    shop.confirmPayment(second.getId());
    check(shop.getStatistics().turnover.getValue() == max, "Refund must free the reporting range for retry");
    check(Price(max).percentage(100).getValue() == max && Price(5).percentage(10).getValue() == 1,
          "Percentage must handle the upper price and round half of a kopeck up");
}

void testConsole() {
    ShopFacade shop;
    const Console console;
    std::istringstream input(R"(help
show settings
something unknown
show bogus
show
add product main smartphone "unclosed 1 1 0.3
add product main smartphone Test -1.00 1 0.3
add product main smartphone Test 10.000 1 0.3
add product main smartphone Test 10.00 1 0.3001
add product main nope Test 10 1 0.3
add product main smartphone "Телефон \"тест\"" 10.05 3 0.301
show products main
set price main 999999 9
create order main "Покупатель А" local pickup none 999999:1
confirm payment 999999
set delivery post off
exit
remove product main 1
)");
    std::ostringstream output;
    console.run(shop, input, output);
    const auto result = output.str();
    for (const std::string_view expected :
         {"create order WAREHOUSE", "Prices are RUB", "Factories: bread", "Error: Unknown command",
          "Error: Invalid arguments. Usage: show products", "unclosed quoted text", "Invalid decimal -1.00",
          "Invalid decimal 10.000", "Invalid decimal 0.3001", "Unknown factory nope",
          "10.05 RUB/unit | 0.301", "Телефон \"тест\"", "Unknown product ID 999999",
          "Unknown order ID 999999", "Delivery post: off"}) {
        check(result.find(expected) != std::string::npos, "Expected response from console was missing");
    }
    check(shop.getWarehouse("main").getSize() == 1 && shop.getOrders().empty() &&
              result.find("Removed product") == std::string::npos,
          "Invalid input or exit changed the state");
}
}

int main() {
    try {
        testOrderLifecycle();
        testFailedOrdersAndCancellation();
        testOverflowDoesNotChangeState();
        testConsole();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
