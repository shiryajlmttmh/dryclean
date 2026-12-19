#pragma once

#include <stdexcept>
#include <string>

class ShopException : public std::runtime_error {
public:
    explicit ShopException(const std::string& message);
    virtual std::string title() const;
};
