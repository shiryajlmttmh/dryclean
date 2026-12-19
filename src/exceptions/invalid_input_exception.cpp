#include "exceptions/invalid_input_exception.h"

#include <utility>

InvalidInputException::InvalidInputException(std::string field_name, std::string message)
    : ShopException(message), field_name_(std::move(field_name)) {}

const std::string& InvalidInputException::field_name() const noexcept { return field_name_; }

std::string InvalidInputException::title() const { return "Некорректные данные"; }
