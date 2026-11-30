#ifndef SHOP_CONSOLELOGGER_H
#define SHOP_CONSOLELOGGER_H

#include "StreamLogger.h"

class ConsoleLogger final : public StreamLogger {
public:
    ConsoleLogger();
    explicit ConsoleLogger(std::ostream& output);

private:
    void write(std::string_view record) override;

    std::ostream& output_;
};

#endif
