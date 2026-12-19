#include "exceptions/planning_exception.h"

PlanningException::PlanningException(std::string message, Id item_id)
    : ShopException(message), item_id_(item_id) {}

Id PlanningException::item_id() const noexcept { return item_id_; }

std::string PlanningException::title() const { return "Ошибка планирования"; }
