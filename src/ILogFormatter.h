#ifndef SHOP_ILOGFORMATTER_H
#define SHOP_ILOGFORMATTER_H

#include "LogEvent.h"

class ILogFormatter {
public:
    virtual ~ILogFormatter() = default;

    [[nodiscard]] virtual std::string format(const LogEvent& event) const = 0;

protected:
    ILogFormatter() = default;
    ILogFormatter(const ILogFormatter&) = default;
    ILogFormatter(ILogFormatter&&) = default;
    ILogFormatter& operator=(const ILogFormatter&) = default;
    ILogFormatter& operator=(ILogFormatter&&) = default;
};

#endif
