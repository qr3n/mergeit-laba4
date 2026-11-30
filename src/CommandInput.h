#ifndef SHOP_COMMANDINPUT_H
#define SHOP_COMMANDINPUT_H

#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>

class CommandInput {
public:
    explicit CommandInput(const std::string& input);

    [[nodiscard]] bool hasNext();
    [[nodiscard]] std::string readWord(std::string_view field);
    void expect(std::string_view word);
    void requireEnd();

    template<class Number>
    [[nodiscard]] Number readNumber(std::string_view field) {
        return parseNumber<Number>(readWord(field), field);
    }

    template<class Number>
    [[nodiscard]] static Number parseNumber(std::string_view value, std::string_view field) {
        std::istringstream input{std::string(value)};
        input.imbue(std::locale::classic());
        Number number{};
        if (!(input >> number) || input.peek() != std::char_traits<char>::eof()) {
            throw std::invalid_argument("Invalid " + std::string(field) + ": " + std::string(value));
        }
        return number;
    }

private:
    std::istringstream input_;
};

#endif
