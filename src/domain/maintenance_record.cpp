#include "domain/maintenance_record.h"

#include <istream>
#include <ostream>

#include "exceptions/exceptions.h"
#include "storage/record_io.h"
#include "services/validation.h"

MaintenanceRecord::MaintenanceRecord(Id employee_id, TimePoint timestamp)
    : employee_id_(employee_id), timestamp_(timestamp) {
    validate();
}

Id MaintenanceRecord::employee_id() const noexcept { return employee_id_; }

TimePoint MaintenanceRecord::timestamp() const noexcept { return timestamp_; }

void MaintenanceRecord::validate() const {
    check_nonzero_id("employee_id", employee_id_);
}

void write_maintenance_record(RecordWriter& writer, const MaintenanceRecord& record) {
    writer.put_id(record.employee_id_);
    writer.put_time(record.timestamp_);
}

MaintenanceRecord read_maintenance_record(RecordReader& reader) {
    MaintenanceRecord record;
    record.employee_id_ = reader.get_id();
    record.timestamp_ = reader.get_time();
    return record;
}

std::ostream& operator<<(std::ostream& os, const MaintenanceRecord& record) {
    RecordWriter writer;
    write_maintenance_record(writer, record);
    return os << writer.str();
}

std::istream& operator>>(std::istream& is, MaintenanceRecord& record) {
    return read_record(is, record, [](MaintenanceRecord& value, RecordReader& reader) {
        value = read_maintenance_record(reader);
    });
}
