#pragma once

#include <string>

#include "exceptions/data_corruption_exception.h"

class IntegrityException : public DataCorruptionException {
public:
    explicit IntegrityException(std::string message);
    std::string title() const override;
};
