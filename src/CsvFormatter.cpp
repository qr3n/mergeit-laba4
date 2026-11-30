#include "CsvFormatter.h"

#include <sstream>

namespace {
void writeField(std::ostream& output, std::string_view value) {
    const bool quoted = value.find('"') != std::string_view::npos;
    if (quoted) {
        output << '"';
    }
    for (const char character : value) {
        switch (character) {
            case ';':
            case '\r':
            case '\n':
                output << ' ';
                break;
            case '"':
                output << "\"\"";
                break;
            default:
                output << character;
        }
    }
    if (quoted) {
        output << '"';
    }
}
}

std::string CsvFormatter::format(const LogEvent& event) const {
    auto timestamp = event.timestamp;
    if (timestamp.size() > 10 && timestamp[10] == 'T') {
        timestamp[10] = ' ';
    }

    std::ostringstream output;
    writeField(output, timestamp);
    output << ';' << toString(event.level) << ';';
    writeField(output, event.source);
    output << ';';
    writeField(output, event.message);
    return output.str();
}
