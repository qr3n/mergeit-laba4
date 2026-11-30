#ifndef SHOP_PRICEMANAGER_H
#define SHOP_PRICEMANAGER_H

#include <string>

class ILogger;
class Product;

class PriceManager {
public:
    explicit PriceManager(ILogger& logger);

    void changePrice(Product& product, double price, const std::string& actor) const;

private:
    ILogger& logger_;
};

#endif
