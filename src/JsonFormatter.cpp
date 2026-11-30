#include "JsonFormatter.h"

#include <json/json.h>

#include <memory>
#include <sstream>
#include <stdexcept>

std::string JsonFormatter::format(const LogEvent& event) const {
    Json::Value record(Json::objectValue);
    record["timestamp"] = event.timestamp;
    record["level"] = std::string(toString(event.level));
    record["source"] = event.source;
    record["message"] = event.message;

    Json::StreamWriterBuilder options;
    options["indentation"] = "";
    options["emitUTF8"] = true;
    const std::unique_ptr<Json::StreamWriter> writer(options.newStreamWriter());
    std::ostringstream output;
    if (writer->write(record, &output) != 0 || !output) {
        throw std::runtime_error("Cannot serialize JSON log event");
    }
    return output.str();
}
