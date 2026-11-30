#ifndef LABASHOP_PRODUCTTYPE_H
#define LABASHOP_PRODUCTTYPE_H

#include "Weight.h"

#include <memory>
#include <string>

class ProductType {
public:
    [[nodiscard]] static std::shared_ptr<const ProductType> getType(const std::string& category,
                                                                    Weight weight);

    const std::string category;
    const Weight unitWeight;

private:
    ProductType(const std::string& category, Weight weight);
};

#endif
