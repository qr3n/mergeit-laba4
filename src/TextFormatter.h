#ifndef SHOP_TEXTFORMATTER_H
#define SHOP_TEXTFORMATTER_H

#include "ILogFormatter.h"

class TextFormatter final : public ILogFormatter {
public:
    [[nodiscard]] std::string format(const LogEvent& event) const override;
};

#endif
