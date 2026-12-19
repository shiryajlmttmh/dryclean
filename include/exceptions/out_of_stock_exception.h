#pragma once

#include <string>

#include "exceptions/shop_exception.h"

class OutOfStockException : public ShopException {
public:
    OutOfStockException(std::string material_name, double required, double available);
    const std::string& material_name() const noexcept;
    double required() const noexcept;
    double available() const noexcept;
    std::string title() const override;

private:
    std::string material_name_;
    double required_;
    double available_;
};
