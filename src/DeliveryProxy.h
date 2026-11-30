#ifndef ORDERS_DELIVERYPROXY_H
#define ORDERS_DELIVERYPROXY_H

#include "Delivery.h"
#include "Weight.h"

#include <map>
#include <set>

class DeliveryProxy final : public Delivery {
public:
    DeliveryProxy(std::shared_ptr<const Delivery> delivery, Weight maxWeight, std::set<std::string> regions);

    [[nodiscard]] Price getCost(const Order& order) const override;
    [[nodiscard]] std::string getEstimatedTime() const override;
    [[nodiscard]] bool isAvailable(const Order& order) const override;
    [[nodiscard]] Weight getMaxWeight() const noexcept;
    [[nodiscard]] const std::set<std::string>& getRegions() const noexcept;
    [[nodiscard]] bool isEnabled() const noexcept;
    void setEnabled(bool enabled) noexcept;

private:
    std::shared_ptr<const Delivery> realDelivery_;
    Weight maxWeight_;
    std::set<std::string> regions_;
    bool enabled_ = true;
    mutable std::map<std::pair<std::string, std::int64_t>, Price> costs_;
};

#endif
