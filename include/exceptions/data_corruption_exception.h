#pragma once

#include "exceptions/shop_exception.h"

class DataCorruptionException : public ShopException {
public:
    using ShopException::ShopException;
};
