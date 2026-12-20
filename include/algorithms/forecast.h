#pragma once

#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

#include "domain/types.h"

struct BatchForecast {
    TimePoint start;
    TimePoint end;
    TimePoint release;
    BatchStatus status;
    bool lower_bound;
};

struct MachineForecast {
    TimePoint available_at;
    bool reserved = false;
    bool awaiting_confirmation = false;
    bool has_scheduled_batches = false;
};

struct OrderForecast {
    std::optional<TimePoint> ready_at;
    bool lower_bound = false;
    bool overdue = false;
    bool at_risk = false;
};

template <class T>
class ForecastTable {
public:
    ForecastTable() = default;
    ForecastTable(const ForecastTable& other)
        : entries_(other.entries_ ? std::make_unique<Entries>(*other.entries_) : nullptr) {}
    ForecastTable(ForecastTable&&) noexcept = default;
    ~ForecastTable() = default;

    ForecastTable& operator=(const ForecastTable& other) {
        ForecastTable copy(other);
        entries_.swap(copy.entries_);
        return *this;
    }

    ForecastTable& operator=(ForecastTable&&) noexcept = default;

    void emplace(Id id, T value) {
        if (!entries_) entries_ = std::make_unique<Entries>();
        entries_->emplace(id, std::move(value));
    }

    T& at(Id id) { return entries().at(id); }
    const T& at(Id id) const { return std::as_const(entries()).at(id); }

private:
    using Entries = std::map<Id, T>;

    Entries& entries() const {
        if (!entries_) throw std::out_of_range("идентификатор отсутствует в прогнозе");
        return *entries_;
    }

    std::unique_ptr<Entries> entries_;
};

struct ShopForecast {
    TimePoint now;
    ForecastTable<BatchForecast> batches;
    ForecastTable<MachineForecast> machines;
    ForecastTable<OrderForecast> orders;
};
