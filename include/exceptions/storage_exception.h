#pragma once

#include <filesystem>
#include <string>

#include "exceptions/shop_exception.h"

class StorageException : public ShopException {
public:
    StorageException(std::filesystem::path path, std::string message);
    const std::filesystem::path& path() const noexcept;
    std::string title() const override;

private:
    std::filesystem::path path_;
};
