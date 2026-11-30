#ifndef SHOP_LOG_H
#define SHOP_LOG_H

#include "ILogger.h"

#include <cstdio>
#include <exception>
#include <locale>
#include <sstream>
#include <utility>

template<class... Parts>
void recordLog(ILogger* const logger, LogLevel level, std::string_view source,
               Parts&&... parts) noexcept {
    if (logger == nullptr || !logger->isEnabled()) {
        return;
    }
    try {
        std::ostringstream message;
        message.imbue(std::locale::classic());
        (message << ... << std::forward<Parts>(parts));
        logger->log(LogEvent(source, level, message.str()));
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Logging failed: %s\n", error.what());
    } catch (...) {
        std::fputs("Logging failed\n", stderr);
    }
}

#endif
