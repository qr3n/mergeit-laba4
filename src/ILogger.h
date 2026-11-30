#ifndef SHOP_ILOGGER_H
#define SHOP_ILOGGER_H

#include "ILogFormatter.h"

#include <memory>

class ILogger {
public:
    virtual ~ILogger() = default;

    virtual void log(const LogEvent& event) = 0;
    virtual void setFormatter(std::unique_ptr<ILogFormatter> formatter) = 0;
    [[nodiscard]] virtual bool isEnabled() const noexcept { return true; }

    ILogger(const ILogger&) = delete;
    ILogger(ILogger&&) = delete;
    ILogger& operator=(const ILogger&) = delete;
    ILogger& operator=(ILogger&&) = delete;

protected:
    ILogger() = default;

    virtual void write(std::string_view record) = 0;

private:
    friend class LoggingProxy;
};

#endif
