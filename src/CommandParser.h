#ifndef SHOP_COMMANDPARSER_H
#define SHOP_COMMANDPARSER_H

#include "CommandHandler.h"

class CommandParser {
public:
    CommandParser();
    CommandParser(const CommandParser&) = delete;
    CommandParser(CommandParser&&) = delete;
    CommandParser& operator=(const CommandParser&) = delete;
    CommandParser& operator=(CommandParser&&) = delete;
    ~CommandParser() = default;

    [[nodiscard]] CommandPtr parse(std::string_view line) const;

private:
    [[nodiscard]] std::string getHelp() const;

    CommandHandler information_;
    CommandHandler orders_;
    CommandHandler products_;
};

#endif
