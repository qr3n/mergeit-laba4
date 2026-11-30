#include "Console.h"
#include "ShopFacade.h"

#include <istream>
#include <ostream>

void Console::run(ShopFacade& shop, std::istream& input, std::ostream& output) const {
    output << "Shop and warehouse. Enter help for available commands.\n";
    std::string line;
    while (std::getline(input, line)) {
        const auto first = line.find_first_not_of(" \t\r\n\f\v");
        if (first == std::string::npos) {
            continue;
        }
        const auto verb = std::string_view(line).substr(first);
        const auto name = verb.substr(0, verb.find_first_of(" \t\r\n\f\v"));
        if (name != "set_logger" && name != "set_format") {
            shop.logCommand(line);
        }
        try {
            const auto command = parser_.parse(line);
            if (command && command->execute(shop, output) == Command::Result::Exit) {
                return;
            }
        } catch (const std::exception& error) {
            shop.reportError(line, error.what());
            output << "Error: " << error.what() << '\n';
        }
    }
}
