#pragma once

#include <iosfwd>

#include "domain/types.h"

class RecordWriter;
class RecordReader;

class StockRecord {
public:
    StockRecord() = default;
    StockRecord(Id employee_id, TimePoint timestamp, double change, bool from_plan);

    Id employee_id() const noexcept;
    TimePoint timestamp() const noexcept;
    double change() const noexcept;
    bool from_plan() const noexcept;

    void validate() const;

    bool operator==(const StockRecord& other) const = default;

    friend void write_stock_record(RecordWriter& writer, const StockRecord& record);
    friend StockRecord read_stock_record(RecordReader& reader);

private:
    Id employee_id_ = 0;
    TimePoint timestamp_{};
    double change_ = 0.0;
    bool from_plan_ = false;
};

void write_stock_record(RecordWriter& writer, const StockRecord& record);
StockRecord read_stock_record(RecordReader& reader);

std::ostream& operator<<(std::ostream& os, const StockRecord& record);
std::istream& operator>>(std::istream& is, StockRecord& record);
