#include "StreamLogger.h"

#include "TextFormatter.h"

#include <ostream>
#include <stdexcept>
#include <utility>

StreamLogger::StreamLogger() : formatter_(std::make_unique<TextFormatter>()) {}

void StreamLogger::log(const LogEvent& event) {
    write(formatter_->format(event));
}

void StreamLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("Missing log formatter");
    }
    formatter_ = std::move(formatter);
}

void StreamLogger::writeLine(std::ostream& output, std::string_view record) {
    output << record << '\n';
    output.flush();
    if (!output) {
        throw std::ios_base::failure("Cannot write log record");
    }
}
