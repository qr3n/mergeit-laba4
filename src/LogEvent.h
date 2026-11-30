#ifndef SHOP_LOGEVENT_H
#define SHOP_LOGEVENT_H

#include <cstdint>
#include <string>
#include <string_view>

enum class LogLevel : std::uint8_t {
    Info,
    Warning,
    Error,
    Alert
};

[[nodiscard]] std::string_view toString(LogLevel level);

struct LogEvent {
    LogEvent(std::string_view source, LogLevel level, std::string_view message);

    [[nodiscard]] static std::string getCurrentTimestamp();

    std::string timestamp;
    LogLevel level;
    std::string source;
    std::string message;
};

#endif
