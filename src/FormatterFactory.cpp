#include "FormatterFactory.h"

#include "CsvFormatter.h"
#include "JsonFormatter.h"
#include "TextFormatter.h"

#include <stdexcept>

std::unique_ptr<ILogFormatter> createFormatter(std::string_view type) {
    if (type == "text") {
        return std::make_unique<TextFormatter>();
    }
    if (type == "json") {
        return std::make_unique<JsonFormatter>();
    }
    if (type == "csv") {
        return std::make_unique<CsvFormatter>();
    }
    throw std::invalid_argument("Unknown log format: " + std::string(type));
}
