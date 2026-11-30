#include "ShopSettings.h"

#include "CashbackDiscount.h"
#include "CourierDelivery.h"
#include "FreeDeliveryDiscount.h"
#include "GiftDiscount.h"
#include "PercentDiscount.h"
#include "PickupDelivery.h"
#include "PostDelivery.h"

#include <limits>
#include <stdexcept>

ShopSettings::ShopSettings()
    : deliveries_{{"courier", std::make_shared<DeliveryProxy>(std::make_shared<CourierDelivery>(), Weight(20),
                                                              std::set<std::string>{"local"})},
                  {"post", std::make_shared<DeliveryProxy>(std::make_shared<PostDelivery>(), Weight(10),
                                                           std::set<std::string>{"local", "remote"})},
                  {"pickup", std::make_shared<DeliveryProxy>(
                                 std::make_shared<PickupDelivery>(),
                                 Weight::fromGrams(std::numeric_limits<std::int64_t>::max()),
                                 std::set<std::string>{"local", "remote"})}},
      promotions_{{"percent", std::make_shared<PercentDiscount>()},
                  {"cashback", std::make_shared<CashbackDiscount>()},
                  {"free-delivery", std::make_shared<FreeDeliveryDiscount>()},
                  {"gift", std::make_shared<GiftDiscount>()}} {}

const std::shared_ptr<DeliveryProxy>& ShopSettings::findDelivery(const std::string& name) const {
    const auto found = deliveries_.find(name);
    if (found == deliveries_.end()) {
        throw std::invalid_argument("Unknown delivery " + name);
    }
    return found->second;
}

std::shared_ptr<const Delivery> ShopSettings::getDelivery(const std::string& name) const {
    return findDelivery(name);
}

const Discount& ShopSettings::getPromotion(const std::string& name) const {
    const auto found = promotions_.find(name);
    if (found == promotions_.end()) {
        throw std::invalid_argument("Unknown promotion " + name);
    }
    return *found->second;
}

std::vector<ShopSettings::DeliveryOption> ShopSettings::getDeliveries() const {
    std::vector<DeliveryOption> result;
    result.reserve(deliveries_.size());
    for (const auto& [name, proxy] : deliveries_) {
        result.push_back({name, proxy});
    }
    return result;
}

std::vector<std::string> ShopSettings::getPromotions() const {
    std::vector<std::string> result;
    result.reserve(promotions_.size());
    for (const auto& entry : promotions_) {
        result.push_back(entry.first);
    }
    return result;
}

void ShopSettings::setDeliveryEnabled(const std::string& name, bool enabled) {
    findDelivery(name)->setEnabled(enabled);
}
