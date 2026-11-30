#ifndef SHOP_JSONFORMATTER_H
#define SHOP_JSONFORMATTER_H

#include "ILogFormatter.h"

class JsonFormatter final : public ILogFormatter {
public:
    [[nodiscard]] std::string format(const LogEvent& event) const override;
};

#endif
