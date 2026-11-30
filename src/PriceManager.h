#ifndef SHOP_PRICEMANAGER_H
#define SHOP_PRICEMANAGER_H

#include "Price.h"

#include <string>

class ILogger;
class Product;

class PriceManager {
public:
    explicit PriceManager(ILogger& logger);
    void changePrice(Product& product, Price price, const std::string& actor) const;

private:
    ILogger& logger_;
};

#endif
