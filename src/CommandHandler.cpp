#include "CommandHandler.h"

#include <stdexcept>
#include <utility>

CommandHandler::CommandHandler(std::string_view verb, Action action, std::unique_ptr<CommandHandler> next)
    : verb_(verb), action_(std::move(action)), next_(std::move(next)) {}

void CommandHandler::handle(std::string_view verb, CommandInput& input, const std::string& actor) const {
    if (verb == verb_) {
        action_(input, actor);
        return;
    }
    if (next_) {
        next_->handle(verb, input, actor);
        return;
    }
    throw std::invalid_argument("Unknown command: " + std::string(verb));
}
