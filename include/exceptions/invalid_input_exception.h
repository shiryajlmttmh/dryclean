#pragma once

#include <string>

#include "exceptions/shop_exception.h"

class InvalidInputException : public ShopException {
public:
    InvalidInputException(std::string field_name, std::string message);
    const std::string& field_name() const noexcept;
    std::string title() const override;

private:
    std::string field_name_;
};
