#ifndef SHOP_SHOPSETTINGS_H
#define SHOP_SHOPSETTINGS_H

#include "DeliveryProxy.h"
#include "Discount.h"

#include <vector>

class ShopSettings {
public:
    struct DeliveryOption {
        std::string name;
        std::shared_ptr<const DeliveryProxy> proxy;
    };

    ShopSettings();

    [[nodiscard]] std::shared_ptr<const Delivery> getDelivery(const std::string& name) const;
    [[nodiscard]] const Discount& getPromotion(const std::string& name) const;
    [[nodiscard]] std::vector<DeliveryOption> getDeliveries() const;
    [[nodiscard]] std::vector<std::string> getPromotions() const;

    void setDeliveryEnabled(const std::string& name, bool enabled);

private:
    [[nodiscard]] const std::shared_ptr<DeliveryProxy>& findDelivery(const std::string& name) const;

    std::map<std::string, std::shared_ptr<DeliveryProxy>> deliveries_;
    std::map<std::string, std::shared_ptr<const Discount>> promotions_;
};

#endif
