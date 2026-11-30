#ifndef SHOP_STREAMLOGGER_H
#define SHOP_STREAMLOGGER_H

#include "ILogger.h"

#include <iosfwd>

class StreamLogger : public ILogger {
public:
    void log(const LogEvent& event) final;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) final;

protected:
    StreamLogger();

    static void writeLine(std::ostream& output, std::string_view record);

private:
    std::unique_ptr<ILogFormatter> formatter_;
};

#endif
