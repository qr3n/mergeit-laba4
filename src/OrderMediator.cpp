#include "OrderMediator.h"

#include <set>
#include <stdexcept>

OrderMediator::OrderMediator(Inventory& inventory, OrderManager& orders, const ShopSettings& settings)
    : inventory_(inventory), orders_(orders), settings_(settings) {}

const Order& OrderMediator::createOrder(const Request& request) {
    if (request.items.empty()) {
        throw std::invalid_argument("An order requires at least one product");
    }
    OrderManager::Options options;
    options.region = request.region;
    options.warehouse = request.warehouse;
    options.deliveryName = request.delivery;
    options.delivery = settings_.getDelivery(request.delivery);
    std::set<std::string> promotionNames;
    for (const auto& name : request.promotions) {
        if (!promotionNames.insert(name).second) {
            throw std::invalid_argument("Duplicate promotion " + name);
        }
        options.promotions.emplace_back(name, std::cref(settings_.getPromotion(name)));
    }

    std::set<int> productIds;
    std::vector<OrderLine> lines;
    std::vector<Reservation> reservations;
    lines.reserve(request.items.size());
    reservations.reserve(request.items.size());
    for (const auto& item : request.items) {
        if (!productIds.insert(item.id).second) {
            throw std::invalid_argument("Duplicate order line for product " + std::to_string(item.id));
        }
        auto& product = inventory_.getProduct(request.warehouse, item.id);
        const int count = item.quantity.getValue();
        if (product.getAvailable() < count) {
            throw std::domain_error("Insufficient stock for product " + std::to_string(item.id) +
                                    " (available: " + std::to_string(product.getAvailable()) + ")");
        }
        lines.emplace_back(product, item.quantity);
        reservations.push_back({std::ref(product), count});
    }

    const auto& order = orders_.createOrder(request.customer, lines, options);
    for (const auto& reservation : reservations) {
        reservation.product.get().reserve(reservation.quantity);
    }
    return order;
}

void OrderMediator::confirmPayment(int id) {
    orders_.updateStatus(id, OrderStatus::Paid);
}

std::vector<OrderMediator::Reservation> OrderMediator::getReservations(const Order& order) const {
    std::vector<Reservation> reservations;
    reservations.reserve(order.getItems().size());
    for (const auto& item : order.getItems()) {
        if (!item.isGift()) {
            auto& product = inventory_.getProduct(order.getWarehouse(), item.getId());
            const int count = item.getQuantity().getValue();
            if (product.getReserved() < count) {
                throw std::logic_error("Order reserve is missing for product " +
                                       std::to_string(item.getId()));
            }
            reservations.push_back({std::ref(product), count});
        }
    }
    return reservations;
}

void OrderMediator::cancelOrder(int id) {
    const auto& order = orders_.getOrder(id);
    if (order.getStatus() != OrderStatus::Pending && order.getStatus() != OrderStatus::Paid) {
        throw std::logic_error("Only pending or paid orders can be cancelled");
    }
    const auto reservations = getReservations(order);
    orders_.updateStatus(id, OrderStatus::Cancelled);
    for (const auto& reservation : reservations) {
        reservation.product.get().release(reservation.quantity);
    }
}

void OrderMediator::shipOrder(int id) {
    const auto& order = orders_.getOrder(id);
    if (order.getStatus() != OrderStatus::Paid) {
        throw std::logic_error("Only paid orders can be shipped");
    }
    const auto reservations = getReservations(order);
    orders_.updateStatus(id, OrderStatus::Shipped);
    for (const auto& reservation : reservations) {
        reservation.product.get().ship(reservation.quantity);
    }
}

void OrderMediator::confirmDelivery(int id) {
    orders_.updateStatus(id, OrderStatus::Delivered);
}
