#ifndef SHOP_ERRORHANDLER_H
#define SHOP_ERRORHANDLER_H

#include <string_view>

class ILogger;

class ErrorHandler {
public:
    explicit ErrorHandler(ILogger& logger);

    void reportError(std::string_view command, std::string_view message) const noexcept;

private:
    ILogger& logger_;
};

#endif
