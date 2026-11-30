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

std::size_t occurrences(std::string_view text, std::string_view part) {
    std::size_t count = 0;
    for (auto found = text.find(part); found != std::string_view::npos; found = text.find(part, found + part.size())) {
        ++count;
    }
    return count;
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

void testShop() {
    std::ostringstream output;
    const auto logger = std::make_shared<LoggingProxy>();
    logger->setLogger(std::make_unique<ConsoleLogger>(output));
    ShopFacade shop(logger, OrderManager::Limits{1, 2});
    const auto run = [&shop](const std::string& command) {
        return shop.processInput(command, "admin");
    };

    check(run("add product \"Tea bag\" 100 5 2"), "Add product");
    check(!run("add product Broken 100 0") && run("add product Milk 40 2"), "Failed product creation rolls back");
    check(run("move stock Main Secondary 1 2"), "Transfer stock");
    check(!run("move stock Main Secondary 1 4"), "Failed transfer does not change stock");
    check(run("receive stock Secondary 1 2") && run("ship stock Secondary 1 1") &&
          run("write_off stock Secondary 1 2"), "Warehouse operations");
    check(run("show warehouse Secondary"), "Secondary stock presentation");
    check(!run("create order 1:4"), "Insufficient stock");
    check(!run("create order 1:2 2:3"), "Multi-item order with shortage is rejected");
    check(run("create order 1 1 2 --region remote"), "Repeated IDs become one order line");
    check(!run("create order 1"), "Customer order limit");
    check(!run("ship order 101") && !run("set_delivery 101 courier"), "Unpaid shipment and unsupported region");
    check(logger->isEnabled() && run("set_logger null"), "Switch to disabled mode");
    const auto before = output.str();
    check(run("cancel order 101"), "Cancellation works with logging disabled");
    check(output.str() == before, "No records while disabled");
    logger->setLogger(std::make_unique<ConsoleLogger>(output));
    check(run("show warehouse") && run("show order 101"), "Cancelled order returns stock");
    check(run("create order 1:3") && run("set_delivery 102 courier"), "New order releases the limit and supports courier");
    check(run("change price \"Tea bag\" 850"), "Price change");
    check(run("pay order 102") && run("ship order 102") && run("deliver order 102"), "Order lifecycle");
    check(run("status") && run("show warehouse") && run("show order 102"), "Paid order and stock summaries");
    check(!run("create order 1") && !run("cancel order 102"), "Shipped stock cannot be reused");

    const auto log = output.str();
    check(log.find("[USER] create order 1:3 (user: admin)") != std::string::npos &&
          log.find("[WAREHOUSE] Main received #1 Tea bag | price 100 RUB | quantity 5") != std::string::npos &&
          log.find("[ORDER] Created #101") != std::string::npos &&
          log.find("[PRICE] Tea bag: 100.00 -> 850.00 (user: admin)") != std::string::npos,
          "User, warehouse, orders and price are logged");
    check(log.find("[ERROR] [ERROR] create order 1:4: Insufficient stock") != std::string::npos &&
          log.find("[ERROR] [ERROR] create order 1: Active order limit reached") != std::string::npos &&
          log.find("[ERROR] [ERROR] ship order 101: Payment not confirmed") != std::string::npos &&
          log.find("[ERROR] [ERROR] set_delivery 101 courier: Order #101: Delivery unavailable") != std::string::npos,
          "Stock, limits and delivery errors are logged");
    check(log.find("Warehouse Secondary | stock Tea bag=1") != std::string::npos &&
          log.find("Warehouse Main | stock Tea bag=3 Milk=2") != std::string::npos &&
          log.find("Warehouse Main | stock Tea bag=0 Milk=2") != std::string::npos &&
          log.find("#101 admin cancelled") != std::string::npos &&
          log.find("#102 admin delivered | 6 kg | 800 RUB") != std::string::npos &&
          log.find("Active orders: 0 | turnover: 800 RUB") != std::string::npos,
          "Stock and price snapshots survive the full lifecycle");
    check(occurrences(log, "Moved 2 units of Tea bag from Main to Secondary") == 1 &&
          occurrences(log, "#102 status changed from pending to paid") == 1 &&
          occurrences(log, "#102 status changed from paid to shipped") == 1 &&
          occurrences(log, "#102 assigned delivery courier") == 1 &&
          occurrences(log, "#101 status changed from pending to cancelled") == 0,
          "No duplicates across observers or proxies, and no disabled event");
}

void testProductAssignment() {
    const auto type = ProductType::getType("Assignment", 2, 100);
    const Product original(1, type, 3);
    Product assigned(2, type, 1);
    assigned = original;
    assigned.changeQuantity(-2);
    assigned.setPrice(50);
    check(assigned.getTotalPrice() == 50 && original.getTotalPrice() == 300 &&
          original.getWeight() == 6 && assigned.getWeight() == 2,
          "Product assignment copies mutable fields independently");
}
}

int main() {
    try {
        testFormats();
        testLoggerSwitching();
        testWriteFailure();
        testShop();
        testProductAssignment();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
