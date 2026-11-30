#ifndef SHOP_NULLLOGGER_H
#define SHOP_NULLLOGGER_H

#include "ILogger.h"

class NullLogger final : public ILogger {
public:
    void log(const LogEvent&) override {}
    void setFormatter(std::unique_ptr<ILogFormatter>) override {}
    [[nodiscard]] bool isEnabled() const noexcept override { return false; }

private:
    void write(std::string_view) override {}
};

#endif
