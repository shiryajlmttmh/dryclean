#pragma once

#include <cstddef>
#include <string>

#include "exceptions/data_corruption_exception.h"

inline constexpr std::size_t kWholeFile = 0;

class FileFormatException : public DataCorruptionException {
public:
    FileFormatException(std::string file, std::size_t line, std::string message);
    const std::string& file() const noexcept;
    std::size_t line() const noexcept;
    std::string title() const override;

private:
    std::string file_;
    std::size_t line_;
};
