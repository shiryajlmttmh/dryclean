#include "exceptions/shop_exception.h"

ShopException::ShopException(const std::string& message) : std::runtime_error(message) {}

std::string ShopException::title() const { return "Ошибка"; }
