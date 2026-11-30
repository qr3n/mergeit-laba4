#ifndef SHOP_COMMANDHANDLER_H
#define SHOP_COMMANDHANDLER_H

#include <functional>
#include <memory>
#include <string>
#include <string_view>

class CommandInput;

class CommandHandler {
public:
    using Action = std::function<void(CommandInput&, const std::string& actor)>;

    CommandHandler(std::string_view verb, Action action, std::unique_ptr<CommandHandler> next);

    void handle(std::string_view verb, CommandInput& input, const std::string& actor) const;

private:
    std::string verb_;
    Action action_;
    std::unique_ptr<CommandHandler> next_;
};

#endif
