#include "CommandHandler.h"

#include <ostream>
#include <stdexcept>
#include <utility>

CommandHandler::CommandHandler(std::vector<Entry> entries, const CommandHandler* next)
    : entries_(std::move(entries)), next_(next) {}

CommandPtr CommandHandler::handle(const Tokens& tokens) const {
    if (tokens.empty()) {
        return nullptr;
    }
    for (const auto& entry : entries_) {
        if (entry.verb != tokens.front()) {
            continue;
        }
        if (!entry.subject.empty() && tokens.size() > 1 && entry.subject != tokens[1]) {
            continue;
        }
        const std::string usage = std::string(entry.syntax);
        const std::size_t headerSize = entry.subject.empty() ? 1 : 2;
        if (tokens.size() < headerSize + entry.minArgs || tokens.size() - headerSize > entry.maxArgs) {
            throw std::invalid_argument("Invalid arguments. Usage: " + usage);
        }
        const Tokens arguments(tokens.begin() + static_cast<Tokens::difference_type>(headerSize),
                               tokens.end());
        try {
            return entry.makeCommand(arguments);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument("Invalid arguments: " + std::string(error.what()) +
                                        ". Usage: " + usage);
        }
    }
    return next_ != nullptr ? next_->handle(tokens) : nullptr;
}

void CommandHandler::writeHelp(std::ostream& output) const {
    for (const auto& entry : entries_) {
        output << "  " << entry.syntax << '\n';
    }
    if (next_ != nullptr) {
        next_->writeHelp(output);
    }
}
