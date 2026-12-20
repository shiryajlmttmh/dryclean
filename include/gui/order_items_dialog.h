#pragma once

#include <QDialog>

#include "services/shop.h"

class QLabel;
class QPushButton;
class TableWidget;

class OrderItemsDialog : public QDialog {
    Q_OBJECT

public:
    OrderItemsDialog(DryCleaningShop& shop, Id employee_id, Id order_id, QWidget* parent = nullptr);

private:
    void refresh();
    void add_item();
    void remove_item(Id id);
    void edit_item(Id id);
    QString edit_block() const;

    DryCleaningShop& shop_;
    Id employee_id_;
    Id order_id_;
    QLabel* summary_label_;
    QPushButton* add_button_;
    TableWidget* table_;
};
