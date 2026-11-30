#ifndef SHOP_FORMATTERFACTORY_H
#define SHOP_FORMATTERFACTORY_H

#include "ILogFormatter.h"

#include <memory>

[[nodiscard]] std::unique_ptr<ILogFormatter> createFormatter(std::string_view type);

#endif
