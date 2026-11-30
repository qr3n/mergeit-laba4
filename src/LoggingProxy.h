#ifndef SHOP_LOGGINGPROXY_H
#define SHOP_LOGGINGPROXY_H

#include "ILogger.h"

class LoggingProxy final : public ILogger {
public:
    LoggingProxy();

    void log(const LogEvent& event) override;
    [[nodiscard]] bool isEnabled() const noexcept override;
    void setLogger(std::unique_ptr<ILogger> logger);
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    void setLoggerFromString(std::string_view type, const std::string& path = {});
    void setFormatterFromString(std::string_view type);

private:
    void write(std::string_view record) override;

    std::unique_ptr<ILogger> currentLogger_;
    std::unique_ptr<ILogFormatter> formatter_;
};

#endif
