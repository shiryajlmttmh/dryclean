#pragma once

#include <string>

#include "domain/types.h"
#include "exceptions/shop_exception.h"

class PlanningException : public ShopException {
public:
    explicit PlanningException(std::string message, Id item_id = 0);
    Id item_id() const noexcept;
    std::string title() const override;

private:
    Id item_id_;
};
