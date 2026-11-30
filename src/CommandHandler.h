#ifndef SHOP_COMMANDHANDLER_H
#define SHOP_COMMANDHANDLER_H

#include "Command.h"

#include <string>
#include <string_view>
#include <vector>

class CommandHandler {
public:
    using Tokens = std::vector<std::string>;

    struct Entry {
        std::string_view verb;
        std::string_view subject;
        std::string_view syntax;
        std::size_t minArgs;
        std::size_t maxArgs;
        std::function<CommandPtr(const Tokens&)> makeCommand;
    };

    explicit CommandHandler(std::vector<Entry> entries, const CommandHandler* next = nullptr);

    [[nodiscard]] CommandPtr handle(const Tokens& tokens) const;
    void writeHelp(std::ostream& output) const;

private:
    std::vector<Entry> entries_;
    const CommandHandler* next_;
};

#endif
