#include "TextFormatter.h"

#include <sstream>

namespace {
void writeOnLine(std::ostream& output, std::string_view value) {
    for (const char character : value) {
        if (character == '\n') {
            output << "\\n";
        } else if (character == '\r') {
            output << "\\r";
        } else {
            output << character;
        }
    }
}
}

std::string TextFormatter::format(const LogEvent& event) const {
    auto timestamp = event.timestamp;
    if (timestamp.size() > 10 && timestamp[10] == 'T') {
        timestamp[10] = ' ';
    }

    std::ostringstream output;
    output << '[' << timestamp << "] [" << toString(event.level) << "] [";
    writeOnLine(output, event.source);
    output << "] ";
    writeOnLine(output, event.message);
    return output.str();
}
