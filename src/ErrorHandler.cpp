#include "ErrorHandler.h"

#include "Log.h"

ErrorHandler::ErrorHandler(ILogger& logger) : logger_(logger) {}

void ErrorHandler::reportError(std::string_view command, std::string_view message) const noexcept {
    recordLog(&logger_, LogLevel::Error, "ERROR", command, ": ", message);
}
