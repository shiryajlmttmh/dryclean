#include "domain/stock_record.h"

#include <cmath>
#include <istream>
#include <ostream>

#include "exceptions/exceptions.h"
#include "storage/record_io.h"
#include "services/validation.h"

StockRecord::StockRecord(Id employee_id, TimePoint timestamp, double change, bool from_plan)
    : employee_id_(employee_id), timestamp_(timestamp), change_(change), from_plan_(from_plan) {
    validate();
}

Id StockRecord::employee_id() const noexcept { return employee_id_; }

TimePoint StockRecord::timestamp() const noexcept { return timestamp_; }

double StockRecord::change() const noexcept { return change_; }

bool StockRecord::from_plan() const noexcept { return from_plan_; }

void StockRecord::validate() const {
    check_nonzero_id("employee_id", employee_id_);
    if (!std::isfinite(change_) || change_ == 0.0 || (from_plan_ && change_ > 0.0)) {
        throw InvalidInputException("stock", "некорректное изменение остатка");
    }
}

void write_stock_record(RecordWriter& writer, const StockRecord& record) {
    writer.put_id(record.employee_id_);
    writer.put_time(record.timestamp_);
    writer.put_double(record.change_);
    writer.put_bool(record.from_plan_);
}

StockRecord read_stock_record(RecordReader& reader) {
    StockRecord record;
    record.employee_id_ = reader.get_id();
    record.timestamp_ = reader.get_time();
    record.change_ = reader.get_double();
    record.from_plan_ = reader.get_bool();
    return record;
}

std::ostream& operator<<(std::ostream& os, const StockRecord& record) {
    RecordWriter writer;
    write_stock_record(writer, record);
    return os << writer.str();
}

std::istream& operator>>(std::istream& is, StockRecord& record) {
    return read_record(is, record, [](StockRecord& value, RecordReader& reader) {
        value = read_stock_record(reader);
    });
}
