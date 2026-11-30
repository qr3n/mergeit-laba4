#include "ProductType.h"

#include <map>
#include <stdexcept>

ProductType::ProductType(const std::string& category, Weight weight)
    : category(category), unitWeight(weight) {}

std::shared_ptr<const ProductType> ProductType::getType(const std::string& category, Weight weight) {
    if (category.empty()) {
        throw std::invalid_argument("Product category is required");
    }
    static std::map<std::pair<std::string, std::int64_t>, std::shared_ptr<const ProductType>> types;
    const auto key = std::make_pair(category, weight.getGrams());
    const auto found = types.find(key);
    if (found != types.end()) {
        return found->second;
    }
    const std::shared_ptr<const ProductType> type(new ProductType(category, weight));
    return types.emplace(key, type).first->second;
}
