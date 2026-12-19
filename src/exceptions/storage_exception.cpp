#include "exceptions/storage_exception.h"

#include <utility>

StorageException::StorageException(std::filesystem::path path, std::string message)
    : ShopException(message), path_(std::move(path)) {}

const std::filesystem::path& StorageException::path() const noexcept { return path_; }

std::string StorageException::title() const { return "Ошибка хранилища"; }
