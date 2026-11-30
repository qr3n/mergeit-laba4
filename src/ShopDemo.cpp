#include "ShopDemo.h"

#include "ShopFacade.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

void runShopDemo(const std::string& logPath) {
    ShopFacade shop;
    std::ostringstream fileCommand;
    fileCommand << "set_logger file " << std::quoted(logPath);

    struct Step {
        std::string command;
        bool expected = true;
    };

    const Step steps[] = {
        {"set_logger console"},
        {"set_format text"},
        {"add product Smartphone 100 2"},
        {"create order 1"},
        {"set_logger null"},
        {"add product Laptop 999.99 3"},
        {fileCommand.str()},
        {"set_format json"},
        {"change price Laptop 850"},
        {"set_logger console"},
        {"set_format text"},
        {"ship order 101", false},
        {"set_logger null"},
        {"cancel order 101"},
        {"set_logger console"},
        {"status"},
        {"set_format csv"},
        {"show warehouse"},
        {"set_format text"},
        {"show warehouse"}
    };
    for (const auto& step : steps) {
        if (shop.processInput(step.command, "admin") != step.expected) {
            throw std::runtime_error("Unexpected demonstration result: " + step.command);
        }
    }
}
