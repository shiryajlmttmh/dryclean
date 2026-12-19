#include "exceptions/file_format_exception.h"

#include <utility>

FileFormatException::FileFormatException(std::string file, std::size_t line, std::string message)
    : DataCorruptionException(message), file_(std::move(file)), line_(line) {}

const std::string& FileFormatException::file() const noexcept { return file_; }

std::size_t FileFormatException::line() const noexcept { return line_; }

std::string FileFormatException::title() const { return "Ошибка формата файла"; }
