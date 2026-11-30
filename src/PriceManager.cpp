#include "PriceManager.h"

#include "Log.h"
#include "Product.h"

#include <iomanip>

PriceManager::PriceManager(ILogger& logger) : logger_(logger) {}

void PriceManager::changePrice(Product& product, double price, const std::string& actor) const {
    const double previous = product.getPrice();
    product.setPrice(price);
    recordLog(&logger_, LogLevel::Info, "PRICE", product.getName(), ": ", std::fixed,
              std::setprecision(2), previous, " -> ", product.getPrice(), " (user: ", actor, ')');
}
