#include "gui/history_dialog.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <vector>

#include "utils/display.h"
#include "gui/qt_convert.h"
#include "gui/table_utils.h"
#include "services/shop.h"

namespace {

constexpr int kHistoryWidth = 580;
constexpr int kStockHistoryWidth = 740;
constexpr int kHistoryHeight = 320;
constexpr int kAmountPrecision = 12;

enum HistoryColumn { HistoryTimestamp, HistoryAction, HistoryEmployee, HistoryAmount };

struct HistoryEntry {
    TimePoint timestamp;
    QString action;
    Id employee_id;
    double amount = 0.0;
};

void exec_history(QDialog& dialog, TableWidget* table) {
    table->finish_rows();
    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(table);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    buttons->button(QDialogButtonBox::Close)->setText(QStringLiteral("Закрыть"));
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

void show_history(QWidget* parent, const DryCleaningShop& shop, const QString& title,
                  const std::vector<HistoryEntry>& entries, const QString& action_header,
                  const QString& unit = {}) {
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.resize(unit.isEmpty() ? kHistoryWidth : kStockHistoryWidth, kHistoryHeight);
    QStringList headers{QStringLiteral("Дата и время"), action_header, QStringLiteral("Сотрудник")};
    if (!unit.isEmpty()) headers << QStringLiteral("Количество, %1").arg(unit);
    auto* table = new TableWidget(headers, &dialog);
    table->set_text_columns({HistoryEmployee});
    table->set_empty_text(QStringLiteral("Записей пока нет."));
    table->reset_rows(static_cast<int>(entries.size()));
    int row = 0;
    for (const auto& entry : entries) {
        set_time_cell(table, row, HistoryTimestamp, entry.timestamp);
        set_cell(table, row, HistoryAction, entry.action);
        const auto& employee = shop.employees().get(entry.employee_id);
        set_cell(table, row, HistoryEmployee, qt_convert::text(employee.name()));
        table->item(row, HistoryEmployee)->setToolTip(qt_convert::text(employee.login()));
        if (!unit.isEmpty()) {
            set_sortable_cell(table, row, HistoryAmount, QString::number(entry.amount, 'g', kAmountPrecision),
                              entry.amount, true);
        }
        ++row;
    }
    exec_history(dialog, table);
}

QString stock_action(const StockRecord& record) {
    if (record.from_plan()) return QStringLiteral("Списание по плану");
    return record.change() > 0.0 ? QStringLiteral("Пополнение") : QStringLiteral("Ручное списание");
}

}

void show_client_history(QWidget* parent, const DryCleaningShop& shop, Id id) {
    enum Column { Number, Created, Status, Items, Cost };
    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("История заказов: %1").arg(qt_convert::text(shop.clients().get(id).name())));
    dialog.resize(kHistoryWidth, kHistoryHeight);
    auto* table = new TableWidget({QStringLiteral("№ заказа"), QStringLiteral("Дата приёма"),
                                   QStringLiteral("Статус"), QStringLiteral("Изделий"),
                                   QStringLiteral("Стоимость")}, &dialog);
    table->set_empty_text(QStringLiteral("У клиента пока нет заказов."));
    auto orders = shop.client_orders(id);
    std::sort(orders.begin(), orders.end(), [](const Order& left, const Order& right) {
        if (left.created_at() == right.created_at()) return left.id() > right.id();
        return left.created_at() > right.created_at();
    });
    table->reset_rows(static_cast<int>(orders.size()));
    int row = 0;
    for (const auto& order : orders) {
        set_cell(table, row, Number, order.id());
        set_time_cell(table, row, Created, order.created_at());
        set_cell(table, row, Status, qt_convert::text(display_name(order.status())));
        set_cell(table, row, Items, order.item_ids().size());
        set_sortable_cell(table, row, Cost, qt_convert::text(format_money(order.total_cost())),
                          order.total_cost(), true);
        ++row;
    }
    exec_history(dialog, table);
}

void show_order_events(QWidget* parent, const DryCleaningShop& shop, Id id) {
    std::vector<HistoryEntry> entries;
    for (const auto& record : shop.orders().get(id).history()) {
        entries.push_back({record.timestamp(), qt_convert::text(display_name(record.status())), record.employee_id()});
    }
    show_history(parent, shop, QStringLiteral("История заказа №%1").arg(id), entries, QStringLiteral("Статус"));
}

void show_batch_history(QWidget* parent, const DryCleaningShop& shop, Id id) {
    const auto& batch = shop.batches().get(id);
    std::vector<HistoryEntry> entries{{batch.created_at(), QStringLiteral("Партия создана"), batch.created_by()}};
    if (batch.started_by()) {
        entries.push_back({*batch.started_at(), QStringLiteral("Обработка начата"), *batch.started_by()});
    }
    if (batch.completed_by()) {
        entries.push_back({*batch.completed_at(), QStringLiteral("Завершение подтверждено"), *batch.completed_by()});
    }
    show_history(parent, shop, QStringLiteral("История партии №%1").arg(id), entries, QStringLiteral("Действие"));
}

void show_maintenance_history(QWidget* parent, const DryCleaningShop& shop, Id id) {
    const auto& machine = shop.machines().get(id);
    std::vector<HistoryEntry> entries;
    for (const auto& record : machine.maintenance_history()) {
        entries.push_back({record.timestamp(), QStringLiteral("ТО выполнено"), record.employee_id()});
    }
    show_history(parent, shop, QStringLiteral("История ТО: %1").arg(qt_convert::text(machine.name())),
                 entries, QStringLiteral("Действие"));
}

void show_stock_history(QWidget* parent, const DryCleaningShop& shop, Id id) {
    const auto& material = shop.materials().get(id);
    std::vector<HistoryEntry> entries;
    for (const auto& record : material.stock_history()) {
        entries.push_back({record.timestamp(), stock_action(record), record.employee_id(), std::abs(record.change())});
    }
    show_history(parent, shop, QStringLiteral("История материала: %1").arg(qt_convert::text(material.name())),
                 entries, QStringLiteral("Операция"), qt_convert::text(material.unit()));
}
