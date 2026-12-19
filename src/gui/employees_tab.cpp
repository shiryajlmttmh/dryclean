#include "gui/employees_tab.h"

#include <array>
#include <algorithm>

#include "utils/display.h"
#include "gui/employee_dialog.h"
#include "gui/qt_convert.h"
#include "gui/table_utils.h"

namespace {

enum EmployeeColumn { EmployeeId, EmployeeName, EmployeeLogin, EmployeeRoleName, EmployeeColumnCount };

constexpr std::array<const char*, EmployeeColumnCount> kEmployeeHeaders{"№", "Имя", "Логин", "Роль"};

}

EmployeesTab::EmployeesTab(DryCleaningShop& shop, Id employee_id, QWidget* parent)
    : TableTab(shop, employee_id, Permission::ManageStaff, make_headers(kEmployeeHeaders),
               {EmployeeName, EmployeeLogin}, parent) {}

void EmployeesTab::fill(TableWidget* table) {
    table->reset_rows(static_cast<int>(shop_.employees().size()));
    int row = 0;
    std::vector<Employee> employees(shop_.employees().begin(), shop_.employees().end());
    std::stable_sort(employees.begin(), employees.end(), [](const Employee& left, const Employee& right) {
        return QString::localeAwareCompare(qt_convert::text(left.name()), qt_convert::text(right.name())) < 0;
    });
    for (const Employee& employee : employees) {
        set_cell(table, row, EmployeeId, employee.id());
        set_cell(table, row, EmployeeName, qt_convert::text(employee.name()));
        set_cell(table, row, EmployeeLogin, qt_convert::text(employee.login()));
        set_cell(table, row, EmployeeRoleName, qt_convert::text(display_name(employee.role())));
        ++row;
    }
}

void EmployeesTab::add_record() {
    EmployeeDialog dialog(
        shop_,         QStringLiteral("Новый сотрудник"), Employee(),
        [this](const Employee& employee) { shop_.add_employee(employee, employee_id_); }, this);
    show_dialog(dialog);
}

void EmployeesTab::edit_record(Id id) {
    EmployeeDialog dialog(
        shop_,         QStringLiteral("Изменение сотрудника"), shop_.employees().get(id),
        [this, id](const Employee& employee) {
            Employee updated = employee;
            updated.set_id(id);
            shop_.update_employee(updated, employee_id_);
        },
        this);
    show_dialog(dialog);
}

void EmployeesTab::remove_record(Id id) { shop_.remove_employee(id, employee_id_); }

QString EmployeesTab::removal_block(Id id) const {
    return qt_convert::text(shop_.employee_removal_block(id, employee_id_));
}
