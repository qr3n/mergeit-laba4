#include "ConsoleLogger.h"
#include "CsvFormatter.h"
#include "FileLogger.h"
#include "JsonFormatter.h"
#include "LoggingProxy.h"
#include "ShopFacade.h"
#include "TextFormatter.h"

#include <json/json.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace {
void check(bool condition, const char* const message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template<class Exception, class Action>
void expectFailure(Action action) {
    try {
        action();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("Expected operation to fail");
}

class TemporaryDirectory {
public:
    TemporaryDirectory()
        : path_(std::filesystem::temp_directory_path() /
                ("shop-logs-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        if (!std::filesystem::create_directory(path_)) {
            throw std::runtime_error("Cannot create test directory");
        }
    }

    ~TemporaryDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory(TemporaryDirectory&&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(TemporaryDirectory&&) = delete;

    [[nodiscard]] std::filesystem::path file(const std::string& name) const {
        return path_ / name;
    }

private:
    std::filesystem::path path_;
};

std::vector<std::string> readLines(const std::filesystem::path& path) {
    std::ifstream input(path);
    check(input.is_open(), "Open written file");
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        lines.push_back(line);
    }
    check(input.eof() && !input.bad(), "Read written file");
    return lines;
}

Json::Value parseJson(const std::string& line) {
    const Json::CharReaderBuilder options;
    Json::Value record;
    std::istringstream input(line);
    check(Json::parseFromStream(options, input, &record, nullptr), "Parse JSON record");
    check(record.isObject() && record.size() == 4, "JSON record shape");
    return record;
}

LogEvent event() {
    LogEvent result("USER", LogLevel::Info, "add product Smartphone");
    check(result.timestamp.size() == 19 && result.timestamp[10] == 'T', "ISO timestamp");
    result.timestamp = "2025-04-07T14:23:01";
    return result;
}

void testFormats() {
    auto record = event();
    check(TextFormatter{}.format(record) == "[2025-04-07 14:23:01] [INFO] [USER] add product Smartphone",
          "Text fields");
    check(CsvFormatter{}.format(record) == "2025-04-07 14:23:01;INFO;USER;add product Smartphone",
          "CSV fields");

    record.level = LogLevel::Alert;
    record.source = "PRICE;\"source\"";
    record.message = "Привет;\\line\r\n\t";
    check(TextFormatter{}.format(record).find("\\r\\n") != std::string::npos,
          "Text escapes line breaks");
    check(CsvFormatter{}.format(record) == "2025-04-07 14:23:01;ALERT;\"PRICE \"\"source\"\"\";Привет \\line  \t",
          "CSV normalization and quote escaping");

    record.message.push_back('\0');
    record.message.push_back('\x01');
    const auto json = JsonFormatter{}.format(record);
    check(json.find_first_of("\r\n") == std::string::npos, "One JSON record per line");
    const auto value = parseJson(json);
    check(value["source"].asString() == record.source && value["message"].asString() == record.message &&
          value["timestamp"].asString() == record.timestamp && value["level"].asString() == "ALERT",
          "JSON round trip for quotes, controls and UTF-8");

    std::ostringstream output;
    ConsoleLogger console(output);
    console.setFormatter(std::make_unique<CsvFormatter>());
    console.log(event());
    check(output.str() == "2025-04-07 14:23:01;INFO;USER;add product Smartphone\n", "Direct console logger");
}

class FailingFormatter final : public ILogFormatter {
public:
    [[nodiscard]] std::string format(const LogEvent&) const override {
        throw std::logic_error("Formatter called after disabling logging");
    }
};

#if defined(__linux__)
std::size_t countOpenFiles(const std::filesystem::path& target) {
    if (!std::filesystem::is_directory("/proc/self/fd")) {
        return 0;
    }
    std::size_t count = 0;
    for (const auto& descriptor : std::filesystem::directory_iterator("/proc/self/fd")) {
        std::error_code error;
        if (std::filesystem::read_symlink(descriptor, error) == target) {
            ++count;
        }
    }
    return count;
}
#endif

void testLoggerSwitching() {
    const TemporaryDirectory directory;
    const auto first = directory.file("first.json");
    const auto second = directory.file("second.csv");
    const auto record = event();
    LoggingProxy proxy;
    proxy.setLoggerFromString("file", first.string());
    proxy.setFormatterFromString("json");
    proxy.log(record);
#if defined(__linux__)
    if (std::filesystem::is_directory("/proc/self/fd")) {
        check(countOpenFiles(first) == 1, "File remains open while logger owns it");
    }
#endif
    expectFailure<std::ios_base::failure>([&] { proxy.setLoggerFromString("file", (first / "missing").string()); });
    expectFailure<std::invalid_argument>([&] { proxy.setFormatterFromString("unknown"); });
    proxy.log(record);

    proxy.setLoggerFromString("file", second.string());
    proxy.log(record);
#if defined(__linux__)
    check(countOpenFiles(first) == 0, "Replacing the destination closes the old file");
#endif
    proxy.setFormatterFromString("csv");
    proxy.log(record);
    proxy.setLoggerFromString("null");
    proxy.setFormatter(std::make_unique<FailingFormatter>());
    proxy.log(record);
#if defined(__linux__)
    check(countOpenFiles(second) == 0, "Disabling logging closes the file");
#endif

    const auto firstLines = readLines(first);
    const auto secondLines = readLines(second);
    check(firstLines.size() == 2 && parseJson(firstLines.back())["source"].asString() == "USER",
          "Failed reconfiguration preserves the old target and format");
    check(secondLines.size() == 2 && parseJson(secondLines.front())["source"].asString() == "USER",
          "Logger switch preserves the format");
    check(secondLines.back() == "2025-04-07 14:23:01;INFO;USER;add product Smartphone",
          "Format can change while a file is open");

    std::ostringstream output;
    proxy.setLogger(std::make_unique<ConsoleLogger>(output));
    proxy.setFormatterFromString("text");
    proxy.log(record);
    check(output.str() == "[2025-04-07 14:23:01] [INFO] [USER] add product Smartphone\n",
          "Console logging resumes");
}

void testWriteFailure() {
    static_assert(!std::is_copy_constructible_v<FileLogger>);
    static_assert(!std::is_copy_assignable_v<FileLogger>);

    std::ostringstream output;
    output.setstate(std::ios::badbit);
    ConsoleLogger logger(output);
    const auto record = event();
    expectFailure<std::ios_base::failure>([&] { logger.log(record); });

#if defined(__linux__)
    const std::filesystem::path full("/dev/full");
    if (std::filesystem::exists(full)) {
        const auto openBefore = countOpenFiles(full);
        expectFailure<std::ios_base::failure>([&] {
            FileLogger file(full.string());
            file.log(record);
        });
        check(countOpenFiles(full) == openBefore, "File closes when writing throws");
    }
#endif
}


}

int main() {
    try {
        testFormats();
        testLoggerSwitching();
        testWriteFailure();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
