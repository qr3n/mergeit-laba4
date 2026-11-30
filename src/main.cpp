#include "ShopDemo.h"
#include "ShopFacade.h"

#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
void runInteractive(const std::string& actor) {
    ShopFacade shop;
    std::string line;
    while (std::getline(std::cin, line)) {
        shop.processInput(line, actor);
    }
    if (!std::cin.eof() || std::cin.bad()) {
        throw std::ios_base::failure("Cannot read commands");
    }
}
}

int main(int argc, char* argv[]) {
    try {
        const std::string_view mode = argc > 1 ? argv[1] : "--demo";
        if (argc <= 3 && mode == "--demo") {
            runShopDemo(argc == 3 ? argv[2] : "logs.json");
        } else if (argc <= 3 && mode == "--interactive") {
            runInteractive(argc == 3 ? argv[2] : "guest");
        } else {
            std::cerr << "Usage: shop [--demo [log-path] | --interactive [user]]\n";
            return 1;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
