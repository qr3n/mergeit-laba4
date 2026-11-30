#include "PriceManager.h"

#include "Log.h"
#include "Product.h"

PriceManager::PriceManager(ILogger& logger) : logger_(logger) {}

void PriceManager::changePrice(Product& product, Price price, const std::string& actor) const {
    const Price previous = product.getPrice();
    product.setPrice(price);
    recordLog(&logger_, LogLevel::Info, "PRICE", product.getName(), ": ", previous,
              " -> ", price, " (user: ", actor, ')');
}
