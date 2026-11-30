#include "ConsoleLogger.h"

#include <iostream>

ConsoleLogger::ConsoleLogger() : ConsoleLogger(std::cout) {}

ConsoleLogger::ConsoleLogger(std::ostream& output) : output_(output) {}

void ConsoleLogger::write(std::string_view record) {
    writeLine(output_, record);
}
