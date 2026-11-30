#include "CommandInput.h"

#include <iomanip>

CommandInput::CommandInput(const std::string& input) : input_(input) {}

bool CommandInput::hasNext() {
    return (input_ >> std::ws).peek() != std::char_traits<char>::eof();
}

std::string CommandInput::readWord(std::string_view field) {
    std::string word;
    if (!(input_ >> std::quoted(word)) || word.empty()) {
        throw std::invalid_argument("Expected " + std::string(field));
    }
    return word;
}

void CommandInput::expect(std::string_view word) {
    if (readWord(word) != word) {
        throw std::invalid_argument("Expected " + std::string(word));
    }
}

void CommandInput::requireEnd() {
    if (hasNext()) {
        throw std::invalid_argument("Unexpected command arguments");
    }
}
