#ifndef SHOP_CONSOLE_H
#define SHOP_CONSOLE_H

#include "CommandParser.h"

class Console {
public:
    void run(ShopFacade& shop, std::istream& input, std::ostream& output) const;

private:
    CommandParser parser_;
};

#endif
