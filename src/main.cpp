#include "Console.h"
#include "ShopFacade.h"

#include <iostream>

int main(int argc, char* argv[]) {
    ShopFacade shop({}, argc > 1 ? argv[1] : "guest");
    const Console console;
    console.run(shop, std::cin, std::cout);
}
