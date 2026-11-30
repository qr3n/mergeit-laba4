#include "LoggingProxy.h"

#include "ConsoleLogger.h"
#include "FileLogger.h"
#include "FormatterFactory.h"
#include "NullLogger.h"
#include "TextFormatter.h"

#include <stdexcept>
#include <utility>

LoggingProxy::LoggingProxy()
    : currentLogger_(std::make_unique<ConsoleLogger>()),
      formatter_(std::make_unique<TextFormatter>()) {}

void LoggingProxy::log(const LogEvent& event) {
    if (isEnabled()) {
        write(formatter_->format(event));
    }
}

bool LoggingProxy::isEnabled() const noexcept {
    return currentLogger_->isEnabled();
}

void LoggingProxy::write(std::string_view record) {
    currentLogger_->write(record);
}

void LoggingProxy::setLogger(std::unique_ptr<ILogger> logger) {
    if (!logger) {
        throw std::invalid_argument("Missing log destination");
    }
    currentLogger_ = std::move(logger);
}

void LoggingProxy::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("Missing log formatter");
    }
    formatter_ = std::move(formatter);
}

void LoggingProxy::setLoggerFromString(std::string_view type, const std::string& path) {
    if (type == "file") {
        if (path.empty()) {
            throw std::invalid_argument("A log file path is required");
        }
        setLogger(std::make_unique<FileLogger>(path));
        return;
    }
    if (!path.empty()) {
        throw std::invalid_argument("Only the file logger accepts a path");
    }
    if (type == "console") {
        setLogger(std::make_unique<ConsoleLogger>());
    } else if (type == "null") {
        setLogger(std::make_unique<NullLogger>());
    } else {
        throw std::invalid_argument("Unknown log destination: " + std::string(type));
    }
}

void LoggingProxy::setFormatterFromString(std::string_view type) {
    setFormatter(createFormatter(type));
}
