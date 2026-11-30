#ifndef SHOP_CSVFORMATTER_H
#define SHOP_CSVFORMATTER_H

#include "ILogFormatter.h"

class CsvFormatter final : public ILogFormatter {
public:
    [[nodiscard]] std::string format(const LogEvent& event) const override;
};

#endif
