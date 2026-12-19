#include "exceptions/out_of_stock_exception.h"

#include <format>
#include <utility>

namespace {
constexpr int kStockAmountDecimals = 2;
}

OutOfStockException::OutOfStockException(std::string material_name, double required, double available)
    : ShopException(std::format("Недостаточно материала «{}»: требуется {:.{}f}, доступно {:.{}f}", material_name,
                                required, kStockAmountDecimals, available, kStockAmountDecimals)),
      material_name_(std::move(material_name)),
      required_(required),
      available_(available) {}

const std::string& OutOfStockException::material_name() const noexcept { return material_name_; }

double OutOfStockException::required() const noexcept { return required_; }

double OutOfStockException::available() const noexcept { return available_; }

std::string OutOfStockException::title() const { return "Недостаточно материала"; }
