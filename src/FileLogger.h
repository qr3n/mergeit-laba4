#ifndef SHOP_FILELOGGER_H
#define SHOP_FILELOGGER_H

#include "StreamLogger.h"

#include <fstream>

class FileLogger final : public StreamLogger {
public:
    explicit FileLogger(const std::string& path);

private:
    void write(std::string_view record) override;

    std::ofstream file_;
};

#endif
