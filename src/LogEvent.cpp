#include "LogEvent.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <locale>
#include <mutex>
#include <sstream>
#include <stdexcept>

std::string_view toString(LogLevel level) {
    switch (level) {
        case LogLevel::Info: return "INFO";
        case LogLevel::Warning: return "WARNING";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Alert: return "ALERT";
    }
    throw std::invalid_argument("Unknown log level");
}

LogEvent::LogEvent(std::string_view source, LogLevel level, std::string_view message)
    : timestamp(getCurrentTimestamp()), level(level), source(source), message(message) {}

std::string LogEvent::getCurrentTimestamp() {
    const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    const auto utc = [now] {
        static std::mutex mutex;
        const std::lock_guard lock(mutex);
        const auto* const time = std::gmtime(&now);
        if (time == nullptr) {
            throw std::runtime_error("Cannot convert log timestamp");
        }
        return *time;
    }();

    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << std::put_time(&utc, "%Y-%m-%dT%H:%M:%S");
    return output.str();
}
