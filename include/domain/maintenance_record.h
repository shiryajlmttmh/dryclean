#pragma once

#include <iosfwd>

#include "domain/types.h"

class RecordWriter;
class RecordReader;

class MaintenanceRecord {
public:
    MaintenanceRecord() = default;
    MaintenanceRecord(Id employee_id, TimePoint timestamp);

    Id employee_id() const noexcept;
    TimePoint timestamp() const noexcept;

    void validate() const;

    bool operator==(const MaintenanceRecord& other) const = default;

    friend void write_maintenance_record(RecordWriter& writer, const MaintenanceRecord& record);
    friend MaintenanceRecord read_maintenance_record(RecordReader& reader);

private:
    Id employee_id_ = 0;
    TimePoint timestamp_{};
};

void write_maintenance_record(RecordWriter& writer, const MaintenanceRecord& record);
MaintenanceRecord read_maintenance_record(RecordReader& reader);

std::ostream& operator<<(std::ostream& os, const MaintenanceRecord& record);
std::istream& operator>>(std::istream& is, MaintenanceRecord& record);
