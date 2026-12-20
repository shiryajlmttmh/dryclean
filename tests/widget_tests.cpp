#include <QtTest>
#include <QAbstractButton>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGraphicsView>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QProxyStyle>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <fstream>

#include "gui/client_dialog.h"
#include "gui/employee_dialog.h"
#include "gui/item_dialog.h"
#include "gui/login_dialog.h"
#include "gui/machine_dialog.h"
#include "gui/main_window.h"
#include "gui/material_dialog.h"
#include "gui/order_dialog.h"
#include "gui/order_items_dialog.h"
#include "gui/planning_tab.h"
#include "gui/startup.h"
#include "gui/table_utils.h"
#include "shop_fixture.h"

namespace {

bool click(QWidget& parent, const QString& name) {
    for (auto* button : parent.findChildren<QAbstractButton*>()) {
        if (button->isEnabled() && (button->text() == name || button->accessibleName() == name)) {
            button->click();
            return true;
        }
    }
    return false;
}

QLineEdit* find_field(QWidget& parent, const QString& placeholder) {
    for (auto* field : parent.findChildren<QLineEdit*>()) {
        if (field->placeholderText() == placeholder) return field;
    }
    return nullptr;
}

template <class Dialog, class Action>
void handle_dialog(Action action) {
    QTimer::singleShot(0, qApp, [action = std::move(action)] {
        auto* modal = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (auto* dialog = dynamic_cast<Dialog*>(modal)) {
            action(*dialog);
        } else {
            QTest::qFail("Ожидаемое диалоговое окно не открыто", __FILE__, __LINE__);
        }
        if (modal && modal->isVisible()) modal->reject();
    });
}

bool trigger(QWidget& parent, const QString& title) {
    for (auto* action : parent.findChildren<QAction*>()) {
        if (action->text() == title && action->isEnabled()) {
            action->trigger();
            return true;
        }
    }
    return false;
}

QWidget* find_tab(QTabWidget& tabs, const QString& name) {
    for (int index = 0; index < tabs.count(); ++index) {
        if (tabs.tabText(index) == name) {
            tabs.setCurrentIndex(index);
            return tabs.currentWidget();
        }
    }
    return nullptr;
}

void answer_message(QMessageBox::StandardButton answer) {
    handle_dialog<QMessageBox>([answer](QMessageBox& message) {
        auto* button = message.button(answer);
        QVERIFY(button);
        button->click();
    });
}

class WidgetTests : public QObject {
    Q_OBJECT

private slots:
    void signs_in_and_configures_the_initial_account();
    void recovers_a_damaged_snapshot_at_startup();
    void edits_condition_and_service_order();
    void separates_stain_removal_from_cleaning_data();
    void separates_stain_removal_from_cleaning();
    void accepts_an_order_through_the_dialog();
    void refreshes_tabs_and_confirms_a_plan();
    void shows_exact_machine_availability_until_another_batch_is_scheduled();
    void manages_customers_from_the_main_window();
    void shows_only_the_selected_clients_orders();
    void displays_the_machine_calendar_and_issues_a_completed_order();
    void manages_stock_staff_and_equipment_from_the_tabs();
    void operator_can_service_a_machine();
    void activates_focused_buttons_with_enter();
    void sorts_and_copies_table_cells();
};

void WidgetTests::signs_in_and_configures_the_initial_account() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    DryCleaningShop shop(qt_convert::path(directory.path()));
    QVERIFY(load_shop(shop));
    LoginDialog setup(shop);
    const auto setup_fields = setup.findChildren<QLineEdit*>();
    QCOMPARE(setup_fields.size(), 3);
    setup_fields[1]->setText(QString::fromLatin1(kTestPassword));
    setup_fields[2]->setText(QStringLiteral("other-password"));
    QVERIFY(click(setup, QStringLiteral("Создать и войти")));
    QCOMPARE(setup.result(), int(QDialog::Rejected));
    setup_fields[2]->setText(QString::fromLatin1(kTestPassword));
    QVERIFY(click(setup, QStringLiteral("Создать и войти")));
    QCOMPARE(setup.result(), int(QDialog::Accepted));

    LoginDialog login(shop);
    const auto login_fields = login.findChildren<QLineEdit*>();
    QCOMPARE(login_fields.size(), 2);
    login_fields.front()->setText(QStringLiteral("admin"));
    login_fields.back()->setText(QStringLiteral("incorrect-password"));
    QVERIFY(click(login, QStringLiteral("Войти")));
    QCOMPARE(login.result(), int(QDialog::Rejected));
    login_fields.back()->setText(QString::fromLatin1(kTestPassword));
    QVERIFY(click(login, QStringLiteral("Войти")));
    QCOMPARE(login.employee_id(), setup.employee_id());
}

void WidgetTests::recovers_a_damaged_snapshot_at_startup() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto root = qt_convert::path(directory.path());
    {
        DryCleaningShop shop(root);
        shop.load_all();
        const auto admin = shop.initialize_admin(kAdminLogin, kTestPassword);
        shop.register_client("Анна", "+375291234567", kTestDiscount, admin);
        shop.save_all();
    }
    {
        Storage storage(root);
        const auto current = storage.current_generation();
        QVERIFY(current.has_value());
        std::ofstream damaged(storage.generation_path(*current) / "clients.txt", std::ios::trunc);
        QVERIFY(damaged.good());
    }
    DryCleaningShop shop(root);
    handle_dialog<QMessageBox>([](QMessageBox& dialog) {
        QVERIFY(click(dialog, QStringLiteral("Восстановить данные")));
        answer_message(QMessageBox::Ok);
    });
    QVERIFY(load_shop(shop));
    QVERIFY(shop.clients().empty());
    QVERIFY(!shop.needs_password_setup());
}

void WidgetTests::edits_condition_and_service_order() {
    ShopFixture fixture;
    ItemDialog dialog(fixture.shop, test_item(), QStringLiteral("Изделие"));
    QVERIFY(click(dialog, QStringLiteral("Далее")));
    QVERIFY(click(dialog, QStringLiteral("Добавить пятно или дефект")));
    auto* defect = find_field(dialog, QStringLiteral("например, кофе"));
    auto* description = find_field(dialog, QStringLiteral("необязательно"));
    QVERIFY(defect && description);
    defect->setText(QStringLiteral("Кофе"));
    description->setText(QStringLiteral("Рукав"));
    QVERIFY(click(dialog, QStringLiteral("Далее")));
    QVERIFY(click(dialog, QStringLiteral("Добавить пятно или дефект")));
    QCOMPARE(dialog.findChild<QListWidget*>()->count(), 1);
    QVERIFY(click(dialog, QStringLiteral("Удалить пятно или дефект «Кофе»")));
    QCOMPARE(dialog.findChild<QListWidget*>()->count(), 0);
    defect->setText(QStringLiteral("Кофе"));
    QVERIFY(click(dialog, QStringLiteral("Добавить пятно или дефект")));
    QVERIFY(click(dialog, QStringLiteral("Далее")));
    QVERIFY(click(dialog, QStringLiteral("Добавить этап")));
    QVERIFY(click(dialog, QStringLiteral("Поднять этап")));
    QVERIFY(click(dialog, QStringLiteral("Удалить этап")));
    QVERIFY(click(dialog, QStringLiteral("Добавить этап")));
    QVERIFY(click(dialog, QStringLiteral("Назад")));
    QVERIFY(click(dialog, QStringLiteral("Далее")));
    QVERIFY(click(dialog, QStringLiteral("Готово")));
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
    QCOMPARE(dialog.item().defects().size(), std::size_t{1});
    QCOMPARE(dialog.item().services().size(), std::size_t{2});
}

void WidgetTests::separates_stain_removal_from_cleaning_data() {
    QTest::addColumn<QString>("material");
    QTest::addColumn<ServiceType>("cleaning");
    QTest::newRow("dry") << QStringLiteral("хлопок") << ServiceType::DryCleaning;
    QTest::newRow("wet") << QStringLiteral("хлопок") << ServiceType::WetCleaning;
    QTest::newRow("leather") << QStringLiteral("кожа") << ServiceType::Leather;
    QTest::newRow("fur") << QStringLiteral("натуральный мех") << ServiceType::Leather;
}

void WidgetTests::separates_stain_removal_from_cleaning() {
    QFETCH(QString, material);
    QFETCH(ServiceType, cleaning);
    ShopFixture fixture;
    auto item = test_item();
    item.set_material(material.toStdString());
    item.set_services({cleaning});
    item.add_defect({StainClass::Light, "Кофе", "", 2.0});
    ItemDialog dialog(fixture.shop, item, QStringLiteral("Изделие"));
    QVERIFY(click(dialog, QStringLiteral("Далее")));
    QVERIFY(click(dialog, QStringLiteral("Далее")));
    auto* page = dialog.findChild<QStackedWidget*>()->currentWidget();
    auto* services = page->findChild<QComboBox*>();
    QVERIFY(services);
    services->setCurrentIndex(services->findData(static_cast<int>(ServiceType::StainRemoval)));
    QVERIFY(!click(dialog, QStringLiteral("Добавить этап")));
    QVERIFY(click(dialog, QStringLiteral("Удалить этап")));
    QVERIFY(click(dialog, QStringLiteral("Добавить этап")));
    services->setCurrentIndex(services->findData(static_cast<int>(cleaning)));
    QVERIFY(services->currentIndex() >= 0);
    QVERIFY(!click(dialog, QStringLiteral("Добавить этап")));
    QVERIFY(click(dialog, QStringLiteral("Готово")));
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
    QCOMPARE(dialog.item().services().size(), std::size_t{1});
    QCOMPARE(dialog.item().service_type(), ServiceType::StainRemoval);
}

void WidgetTests::accepts_an_order_through_the_dialog() {
    ShopFixture fixture;
    const auto client = fixture.add_client();
    OrderDialog dialog(fixture.shop, fixture.admin);
    auto* client_choice = dialog.findChild<QComboBox*>();
    QVERIFY(client_choice);
    QCOMPARE(client_choice->currentIndex(), -1);
    QVERIFY(client_choice->currentText().isEmpty());
    client_choice->completer()->setCompletionPrefix(QStringLiteral("123"));
    QCOMPARE(client_choice->completer()->completionCount(), 1);
    client_choice->setCurrentIndex(client_choice->findData(QVariant::fromValue(client)));
    const auto fill_item = [](ItemDialog& item) {
        auto* pages = item.findChild<QStackedWidget*>();
        QVERIFY(pages);
        auto* page = pages->currentWidget();
        auto* name = find_field(*page, QStringLiteral("например, пальто"));
        QVERIFY(name);
        name->setText(QStringLiteral("Пальто"));
        const auto catalogs = page->findChildren<QComboBox*>();
        QCOMPARE(catalogs.size(), 2);
        catalogs.front()->setCurrentIndex(catalogs.front()->findText(QStringLiteral("хлопок")));
        catalogs.back()->setCurrentIndex(catalogs.back()->findText(QStringLiteral("белый")));
        QVERIFY(click(item, QStringLiteral("Далее")));
        QVERIFY(click(item, QStringLiteral("Далее")));
        QVERIFY(click(item, QStringLiteral("Добавить этап")));
        QVERIFY(click(item, QStringLiteral("Готово")));
    };
    handle_dialog<ItemDialog>(fill_item);
    QVERIFY(click(dialog, QStringLiteral("Добавить изделие")));
    QVERIFY(click(dialog, QStringLiteral("Принять заказ")));
    const auto id = dialog.accepted_order_id();
    QVERIFY(id != 0);
    QCOMPARE(fixture.shop.orders().get(id).client_id(), client);

    OrderItemsDialog items(fixture.shop, fixture.admin, id);
    const auto* table = items.findChild<QTableWidget*>();
    QVERIFY(table);
    const auto remove = QStringLiteral("Удалить изделие %1").arg(qt_convert::text(Item::make_tag(id, 1)));
    QVERIFY(!click(items, remove));
    handle_dialog<ItemDialog>(fill_item);
    QVERIFY(click(items, QStringLiteral("Добавить изделие")));
    QCOMPARE(table->rowCount(), 2);
    answer_message(QMessageBox::No);
    QVERIFY(click(items, remove));
    QCOMPARE(table->rowCount(), 2);
    answer_message(QMessageBox::Yes);
    QVERIFY(click(items, remove));
    QCOMPARE(table->rowCount(), 1);
    QCOMPARE(fixture.shop.orders().get(id).item_ids().size(), std::size_t{1});
}

void WidgetTests::refreshes_tabs_and_confirms_a_plan() {
    ShopFixture fixture;
    const auto client = fixture.add_client();
    fixture.add_material();
    fixture.add_machine();
    const auto now = qt_convert::now();
    const auto id = fixture.shop.accept_order({client, {test_item()}, false}, fixture.admin, now);
    MainWindow window(fixture.shop, fixture.admin);
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    window.show();
    for (int i = 0; i < tabs->count(); ++i) {
        tabs->setCurrentIndex(i);
        QApplication::processEvents();
    }
    QVERIFY(QMetaObject::invokeMethod(&window, "refresh"));
    auto* planning = window.findChild<PlanningTab*>();
    QVERIFY(planning);
    tabs->setCurrentWidget(planning);
    QVERIFY(QMetaObject::invokeMethod(planning, "build"));
    QVERIFY(click(*planning, QStringLiteral("Партия 1")));
    QApplication::processEvents();
    QLabel* summary = nullptr;
    QLabel* item = nullptr;
    for (auto* label : planning->findChildren<QLabel*>()) {
        if (!label->isVisible()) continue;
        if (label->text().contains(QStringLiteral("Загрузка"))) summary = label;
        if (label->text().contains(QStringLiteral("· заказ №"))) item = label;
    }
    QVERIFY(summary && item);
    QVERIFY(summary->mapTo(planning, QPoint()).y() > item->mapTo(planning, QPoint()).y());
    handle_dialog<QMessageBox>([](QMessageBox& dialog) {
        auto* button = dialog.button(QMessageBox::Ok);
        QVERIFY(button);
        button->click();
    });
    QVERIFY(QMetaObject::invokeMethod(planning, "confirm"));
    QCOMPARE(fixture.shop.orders().get(id).status(), OrderStatus::InProgress);
    QVERIFY(!fixture.shop.batches().empty());
    auto* batches = find_tab(*tabs, QStringLiteral("Партии"));
    QVERIFY(batches);
    QApplication::processEvents();
    auto* table = batches->findChild<QTableWidget*>();
    QVERIFY(table);
    auto* panel = table->cellWidget(0, table->columnCount() - 1);
    QVERIFY(panel);
    const auto buttons = panel->findChildren<QToolButton*>();
    QCOMPARE(buttons.size(), 2);
    QCOMPARE(buttons.last()->accessibleName(), QStringLiteral("История партии"));
    QVERIFY(buttons.first()->geometry().right() < buttons.last()->geometry().left());
    QVERIFY(QMetaObject::invokeMethod(&window, "save"));
    QVERIFY(!fixture.shop.is_dirty());
    QVERIFY(window.close());
}

void WidgetTests::shows_exact_machine_availability_until_another_batch_is_scheduled() {
    ShopFixture fixture;
    const auto client = fixture.add_client();
    const auto machine = fixture.add_machine();
    fixture.add_material();
    const auto now = qt_convert::now();
    const auto schedule = [&] {
        fixture.shop.accept_order({client, {test_item()}, false}, fixture.admin, now);
        const auto plan = fixture.shop.build_plan(now, fixture.admin);
        return fixture.shop.confirm_plan(plan, fixture.admin, now).front();
    };
    const auto batch = schedule();
    MainWindow window(fixture.shop, fixture.admin);
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    auto* equipment = find_tab(*tabs, QStringLiteral("Оборудование"));
    QVERIFY(equipment);
    auto* table = equipment->findChild<QTableWidget*>();
    QVERIFY(table && table->rowCount() == 1);
    const auto availability = [&] { return table->item(0, 4)->text(); };
    const auto prefix = QStringLiteral("не раньше ");
    const auto end = fixture.shop.batches().get(batch).planned_ready_at();
    QCOMPARE(availability(), prefix + qt_convert::format_time(end));
    fixture.shop.start_batch(batch, fixture.admin, now);
    QVERIFY(QMetaObject::invokeMethod(&window, "refresh"));
    QCOMPARE(availability(), qt_convert::format_time(end));
    schedule();
    QVERIFY(QMetaObject::invokeMethod(&window, "refresh"));
    const auto forecast = fixture.shop.forecast_at(now);
    QCOMPARE(availability(), prefix + qt_convert::format_time(forecast.machines.at(machine).available_at));
    QVERIFY(fixture.shop.forecast_at(end).machines.at(machine).awaiting_confirmation);
}

void WidgetTests::manages_customers_from_the_main_window() {
    ShopFixture fixture;
    MainWindow window(fixture.shop, fixture.admin);
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    auto* clients = find_tab(*tabs, QStringLiteral("Клиенты"));
    QVERIFY(clients);
    handle_dialog<ClientDialog>([](ClientDialog& dialog) {
        const auto fields = dialog.findChildren<QLineEdit*>();
        QVERIFY(fields.size() >= 2);
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        fields[0]->setText(QStringLiteral("Анна"));
        fields[1]->setText(QStringLiteral("+375291234567"));
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*clients, QStringLiteral("Добавить")));
    QCOMPARE(fixture.shop.clients().size(), std::size_t{1});
    const Id id = fixture.shop.clients().begin()->id();
    handle_dialog<QDialog>([](QDialog& dialog) {
        auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 0);
    });
    QVERIFY(click(*clients, QStringLiteral("История заказов")));
    handle_dialog<ClientDialog>([](ClientDialog& dialog) {
        auto* field = dialog.findChild<QLineEdit*>();
        QVERIFY(field);
        field->setText(QStringLiteral("Анна Новая"));
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*clients, QStringLiteral("Изменить клиента №%1").arg(id)));
    QCOMPARE(fixture.shop.clients().get(id).name(), std::string("Анна Новая"));
    auto* search = clients->findChild<QLineEdit*>();
    QVERIFY(search);
    search->setText(QStringLiteral("Нет совпадения"));
    search->clear();
    answer_message(QMessageBox::Yes);
    QVERIFY(click(*clients, QStringLiteral("Удалить клиента №%1").arg(id)));
    QVERIFY(fixture.shop.clients().empty());
    answer_message(QMessageBox::Cancel);
    QVERIFY(!window.close());
    answer_message(QMessageBox::Save);
    QVERIFY(window.close());
    QVERIFY(!fixture.shop.is_dirty());
}

void WidgetTests::shows_only_the_selected_clients_orders() {
    ShopFixture fixture;
    const auto client = fixture.add_client();
    const auto other = fixture.shop.register_client("Иван", "+375291234568", kTestDiscount, fixture.admin);
    const auto now = qt_convert::now();
    const auto older = fixture.shop.accept_order({client, {test_item()}, false}, fixture.admin, add_hours(now, -1));
    fixture.shop.accept_order({other, {test_item()}, false}, fixture.admin, now);
    const auto id = fixture.shop.accept_order({client, {test_item()}, false}, fixture.admin, now);
    MainWindow window(fixture.shop, fixture.admin);
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    auto* clients = find_tab(*tabs, QStringLiteral("Клиенты"));
    QVERIFY(clients);
    auto* search = clients->findChild<QLineEdit*>();
    QVERIFY(search);
    search->setText(QStringLiteral("Анна"));
    handle_dialog<QDialog>([id, older](QDialog& dialog) {
        auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 2);
        QCOMPARE(table->item(0, 0)->text(), QString::number(id));
        QCOMPARE(table->item(1, 0)->text(), QString::number(older));
    });
    QVERIFY(click(*clients, QStringLiteral("История заказов")));
}

void WidgetTests::displays_the_machine_calendar_and_issues_a_completed_order() {
    constexpr Hours kHoursSinceAcceptance = 12.0;
    ShopFixture fixture;
    const auto client = fixture.add_client();
    fixture.add_machine();
    fixture.add_material();
    const auto past = add_hours(qt_convert::now(), -kHoursSinceAcceptance);
    const auto order = fixture.shop.accept_order({client, {test_item()}, false}, fixture.admin, past);
    const auto plan = fixture.shop.build_plan(past, fixture.admin);
    const auto batch = fixture.shop.confirm_plan(plan, fixture.admin, past).front();
    const Id worker = fixture.shop.add_employee(test_employee("operator", EmployeeRole::Operator), fixture.admin);
    fixture.shop.start_batch(batch, worker, past);
    fixture.shop.complete_batch(batch, fixture.admin, fixture.shop.batches().get(batch).planned_ready_at());

    MainWindow window(fixture.shop, fixture.admin);
    window.show();
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    auto* batches = find_tab(*tabs, QStringLiteral("Партии"));
    QVERIFY(batches);
    auto* filter = batches->findChild<QTabBar*>();
    QVERIFY(filter);
    filter->setCurrentIndex(1);
    handle_dialog<QDialog>([](QDialog& dialog) {
        const auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 3);
        QCOMPARE(table->item(0, 1)->text(), QStringLiteral("Партия создана"));
        QCOMPARE(table->item(1, 1)->text(), QStringLiteral("Обработка начата"));
        QCOMPARE(table->item(2, 1)->text(), QStringLiteral("Завершение подтверждено"));
        QCOMPARE(table->item(0, 2)->toolTip(), QString::fromUtf8(kAdminLogin));
        QCOMPARE(table->item(1, 2)->toolTip(), QStringLiteral("operator"));
        QCOMPARE(table->item(2, 2)->toolTip(), QString::fromUtf8(kAdminLogin));
        QVERIFY(click(dialog, QStringLiteral("Закрыть")));
    });
    QVERIFY(click(*batches, QStringLiteral("История партии")));
    auto* stock = find_tab(*tabs, QStringLiteral("Склад"));
    QVERIFY(stock);
    handle_dialog<QDialog>([](QDialog& dialog) {
        const auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 1);
        QCOMPARE(table->item(0, 1)->text(), QStringLiteral("Списание по плану"));
        QCOMPARE(table->item(0, 2)->toolTip(), QString::fromUtf8(kAdminLogin));
        QCOMPARE(table->item(0, 3)->text().toDouble(), kMaterialConsumption * kItemWeight);
        QVERIFY(click(dialog, QStringLiteral("Закрыть")));
    });
    QVERIFY(click(*stock, QStringLiteral("История материала")));
    auto* equipment = find_tab(*tabs, QStringLiteral("Оборудование"));
    QVERIFY(equipment);
    QVERIFY(click(*equipment, QStringLiteral("Занятость машины")));
    auto* calendar = equipment->findChild<QDialog*>();
    QVERIFY(calendar);
    auto* view = calendar->findChild<QGraphicsView*>();
    QVERIFY(view);
    QApplication::processEvents();
    QVERIFY(!view->scene()->items().empty());
    QVERIFY(click(*calendar, QStringLiteral("День")));
    QVERIFY(click(*calendar, QStringLiteral("Предыдущий день")));
    QVERIFY(click(*calendar, QStringLiteral("Следующий день")));
    QVERIFY(click(*calendar, QStringLiteral("Неделя")));
    QVERIFY(click(*calendar, QStringLiteral("Предыдущая неделя")));
    QVERIFY(click(*calendar, QStringLiteral("Следующая неделя")));
    QVERIFY(click(*calendar, QStringLiteral("Сегодня")));
    QVERIFY(click(*calendar, QStringLiteral("Закрыть")));
    auto* orders = find_tab(*tabs, QStringLiteral("Заказы"));
    QVERIFY(orders);
    QVERIFY(click(*orders, QStringLiteral("В обработке")));
    handle_dialog<QDialog>([](QDialog& dialog) {
        const auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 2);
        QVERIFY(click(dialog, QStringLiteral("Закрыть")));
    });
    QVERIFY(trigger(*orders, QStringLiteral("История заказа")));
    handle_dialog<OrderItemsDialog>([](OrderItemsDialog& dialog) {
        const auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 1);
        QVERIFY(click(dialog, QStringLiteral("Закрыть")));
    });
    QVERIFY(trigger(*orders, QStringLiteral("Изделия заказа")));
    QVERIFY(click(*orders, QStringLiteral("Отметить готовым")));
    QVERIFY(click(*orders, QStringLiteral("Готовые")));
    QVERIFY(click(*orders, QStringLiteral("Выдать клиенту")));
    QCOMPARE(fixture.shop.orders().get(order).status(), OrderStatus::Issued);
}

void WidgetTests::manages_stock_staff_and_equipment_from_the_tabs() {
    constexpr double kStockAdjustment = 2.0;
    ShopFixture fixture;
    MainWindow window(fixture.shop, fixture.admin);
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    auto* stock = find_tab(*tabs, QStringLiteral("Склад"));
    QVERIFY(stock);
    handle_dialog<MaterialDialog>([](MaterialDialog& dialog) {
        const auto fields = dialog.findChildren<QLineEdit*>(QString(), Qt::FindDirectChildrenOnly);
        QCOMPARE(fields.size(), 2);
        fields.front()->setText(QStringLiteral("Состав"));
        fields.back()->setText(QStringLiteral("л"));
        auto* service = dialog.findChild<QCheckBox*>();
        QVERIFY(service);
        service->setChecked(true);
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*stock, QStringLiteral("Добавить")));
    QCOMPARE(fixture.shop.materials().size(), std::size_t{1});
    const Id material = fixture.shop.materials().begin()->id();
    handle_dialog<MaterialDialog>([](MaterialDialog& dialog) {
        auto* field = dialog.findChild<QLineEdit*>();
        QVERIFY(field);
        field->setText(QStringLiteral("Состав новый"));
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*stock, QStringLiteral("Изменить запись №%1").arg(material)));
    QCOMPARE(fixture.shop.materials().get(material).name(), std::string("Состав новый"));
    const auto set_amount = [](QInputDialog& dialog) {
        dialog.setDoubleValue(kStockAdjustment);
        dialog.accept();
    };
    handle_dialog<QInputDialog>(set_amount);
    QVERIFY(click(*stock, QStringLiteral("Пополнить")));
    QCOMPARE(fixture.shop.materials().get(material).stock(), kStockAdjustment);
    handle_dialog<QInputDialog>(set_amount);
    QVERIFY(click(*stock, QStringLiteral("Списать")));
    QCOMPARE(fixture.shop.materials().get(material).stock(), 0.0);
    handle_dialog<QDialog>([kStockAdjustment](QDialog& dialog) {
        const auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 2);
        QCOMPARE(table->item(0, 1)->text(), QStringLiteral("Пополнение"));
        QCOMPARE(table->item(1, 1)->text(), QStringLiteral("Ручное списание"));
        QCOMPARE(table->item(1, 3)->text().toDouble(), kStockAdjustment);
        QVERIFY(click(dialog, QStringLiteral("Закрыть")));
    });
    QVERIFY(click(*stock, QStringLiteral("История материала")));
    answer_message(QMessageBox::Yes);
    QVERIFY(click(*stock, QStringLiteral("Удалить запись №%1").arg(material)));
    QVERIFY(fixture.shop.materials().empty());

    auto* employees = find_tab(*tabs, QStringLiteral("Сотрудники"));
    QVERIFY(employees);
    const auto buttons = employees->findChildren<QToolButton*>();
    const auto remove_own_account = std::ranges::find_if(buttons, [&fixture](const QToolButton* button) {
        return button->accessibleName() == QStringLiteral("Удалить запись №%1").arg(fixture.admin);
    });
    QVERIFY(remove_own_account != buttons.end());
    const auto* blocked_button = *remove_own_account;
    QVERIFY(!blocked_button->isEnabled());
    QCOMPARE(blocked_button->toolTip(), QStringLiteral("Нельзя удалить свою учётную запись."));
    QCOMPARE(blocked_button->style()->styleHint(QStyle::SH_ToolTip_WakeUpDelay, nullptr, blocked_button), 250);
    QToolButton other_button;
    const auto* style = qobject_cast<const QProxyStyle*>(other_button.style());
    QVERIFY(style);
    other_button.setToolTip(QStringLiteral("Действие доступно"));
    QCOMPARE(style->styleHint(QStyle::SH_ToolTip_WakeUpDelay, nullptr, &other_button),
             style->baseStyle()->styleHint(QStyle::SH_ToolTip_WakeUpDelay, nullptr, &other_button));
    other_button.setEnabled(false);
    other_button.setToolTip({});
    QCOMPARE(style->styleHint(QStyle::SH_ToolTip_WakeUpDelay, nullptr, &other_button),
             style->baseStyle()->styleHint(QStyle::SH_ToolTip_WakeUpDelay, nullptr, &other_button));

    handle_dialog<EmployeeDialog>([](EmployeeDialog& dialog) {
        const auto fields = dialog.findChildren<QLineEdit*>(QString(), Qt::FindDirectChildrenOnly);
        QCOMPARE(fields.size(), 4);
        fields[0]->setText(QStringLiteral("Приёмщик"));
        fields[1]->setText(QStringLiteral("test-reception"));
        fields[2]->setText(QString::fromLatin1(kTestPassword));
        fields[3]->setText(QString::fromLatin1(kTestPassword));
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*employees, QStringLiteral("Добавить")));
    const Id employee = fixture.shop.authenticate("test-reception", kTestPassword).id();
    handle_dialog<EmployeeDialog>([](EmployeeDialog& dialog) {
        auto* field = dialog.findChild<QLineEdit*>();
        QVERIFY(field);
        field->setText(QStringLiteral("Новый приёмщик"));
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*employees, QStringLiteral("Изменить запись №%1").arg(employee)));
    QCOMPARE(fixture.shop.employees().get(employee).name(), std::string("Новый приёмщик"));
    answer_message(QMessageBox::Yes);
    QVERIFY(click(*employees, QStringLiteral("Удалить запись №%1").arg(employee)));
    QCOMPARE(fixture.shop.employees().size(), std::size_t{1});

    auto* equipment = find_tab(*tabs, QStringLiteral("Оборудование"));
    QVERIFY(equipment);
    handle_dialog<MachineDialog>([](MachineDialog& dialog) {
        auto* field = dialog.findChild<QLineEdit*>();
        QVERIFY(field);
        field->setText(QStringLiteral("Машина"));
        const auto sizes = dialog.findChildren<QDoubleSpinBox*>();
        QCOMPARE(sizes.size(), 2);
        sizes.back()->setValue(kMaintenanceInterval);
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*equipment, QStringLiteral("Добавить")));
    QCOMPARE(fixture.shop.machines().size(), std::size_t{1});
    const Id machine = fixture.shop.machines().begin()->id();
    handle_dialog<MachineDialog>([](MachineDialog& dialog) {
        auto* field = dialog.findChild<QLineEdit*>();
        QVERIFY(field);
        field->setText(QStringLiteral("Машина новая"));
        QVERIFY(click(dialog, QStringLiteral("Сохранить")));
    });
    QVERIFY(click(*equipment, QStringLiteral("Изменить запись №%1").arg(machine)));
    QCOMPARE(fixture.shop.machines().get(machine).name(), std::string("Машина новая"));
    answer_message(QMessageBox::Yes);
    QVERIFY(click(*equipment, QStringLiteral("Выполнить ТО")));
    handle_dialog<QDialog>([](QDialog& dialog) {
        const auto* table = dialog.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 1);
        QCOMPARE(table->item(0, 2)->toolTip(), QString::fromUtf8(kAdminLogin));
        QVERIFY(click(dialog, QStringLiteral("Закрыть")));
    });
    QVERIFY(click(*equipment, QStringLiteral("История ТО")));
    answer_message(QMessageBox::Yes);
    QVERIFY(click(*equipment, QStringLiteral("Удалить запись №%1").arg(machine)));
    QVERIFY(fixture.shop.machines().empty());
}

void WidgetTests::operator_can_service_a_machine() {
    ShopFixture fixture;
    const Id machine = fixture.add_machine();
    const Id worker = fixture.shop.add_employee(test_employee("operator", EmployeeRole::Operator), fixture.admin);
    MainWindow window(fixture.shop, worker);
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    auto* equipment = find_tab(*tabs, QStringLiteral("Оборудование"));
    QVERIFY(equipment);
    answer_message(QMessageBox::Yes);
    QVERIFY(click(*equipment, QStringLiteral("Выполнить ТО")));
    const auto& history = fixture.shop.machines().get(machine).maintenance_history();
    QCOMPARE(history.size(), std::size_t{1});
    QCOMPARE(history.front().employee_id(), worker);
}

void WidgetTests::activates_focused_buttons_with_enter() {
    QDialog dialog;
    QVBoxLayout layout(&dialog);
    QPushButton save(QStringLiteral("Сохранить"));
    save.setDefault(true);
    QToolButton action;
    action.setFocusPolicy(Qt::StrongFocus);
    layout.addWidget(&save);
    layout.addWidget(&action);
    QSignalSpy saves(&save, &QPushButton::clicked);
    QSignalSpy actions(&action, &QToolButton::clicked);
    dialog.show();
    save.setFocus();
    QTRY_VERIFY(save.hasFocus());
    QTest::keyClick(&save, Qt::Key_Tab);
    QVERIFY(action.hasFocus());
    QTest::keyClick(&action, Qt::Key_Return);
    QCOMPARE(actions.count(), 1);
    QTest::keyClick(&action, Qt::Key_Enter, Qt::KeypadModifier);
    QCOMPARE(actions.count(), 2);
    QTest::keyClick(&action, Qt::Key_Space);
    QCOMPARE(actions.count(), 3);
    QCOMPARE(saves.count(), 0);
    save.setFocus();
    QTest::keyClick(&save, Qt::Key_Return);
    QCOMPARE(saves.count(), 1);
}

void WidgetTests::sorts_and_copies_table_cells() {
    TableWidget table({QStringLiteral("Название"), QStringLiteral("Остаток")}, nullptr, true);
    table.set_text_columns({0});
    table.set_empty_text(QStringLiteral("Пока пусто"));
    table.show();
    QApplication::processEvents();
    table.reset_rows(2);
    set_cell(&table, 0, 0, QStringLiteral("Щётка"));
    set_sortable_cell(&table, 0, 1, QStringLiteral("10 л"), 10);
    set_cell(&table, 1, 0, QStringLiteral("Состав"));
    set_sortable_cell(&table, 1, 1, QStringLiteral("2 л"), 2);
    auto* actions = make_row_actions(&table, 0, 1);
    bool edited = false;
    add_edit_action(actions, QStringLiteral("Изменить"), [&edited] { edited = true; });
    auto* menu = add_more_actions(actions, QStringLiteral("Ещё"));
    menu->addAction(QStringLiteral("История"));
    auto* second_menu = add_more_actions(make_row_actions(&table, 1, 2), QStringLiteral("Ещё"));
    table.finish_rows();
    QApplication::processEvents();
    table.setCurrentCell(0, 0);
    table.setFocus();
    QTest::keyClick(&table, Qt::Key_Return);
    auto* edit = qobject_cast<QToolButton*>(QApplication::focusWidget());
    QVERIFY(edit);
    QTest::keyClick(edit, Qt::Key_Return);
    QVERIFY(edited);
    QTest::keyClick(edit, Qt::Key_Tab);
    auto* more = qobject_cast<QToolButton*>(QApplication::focusWidget());
    QVERIFY(more && more->menu() == menu);
    QCOMPARE(more->geometry().right(), second_menu->parentWidget()->geometry().right());
    QSignalSpy opened(menu, &QMenu::aboutToShow);
    QTimer::singleShot(0, menu, &QMenu::close);
    QTest::keyClick(more, Qt::Key_Return);
    QCOMPARE(opened.count(), 1);

    auto* header = table.horizontalHeader();
    const auto position = QPoint(header->sectionViewportPosition(1) + header->sectionSize(1) / 2,
                                 header->height() / 2);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, Qt::NoModifier, position);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, Qt::NoModifier, position);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, Qt::NoModifier, position);
    table.setCurrentCell(0, 0);
    QTest::keyClick(&table, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(table.item(0, 0)->text(), QStringLiteral("Щётка"));
    table.reset_sort();
}

}

int run_widget_tests(const QStringList& arguments) {
    WidgetTests tests;
    return QTest::qExec(&tests, arguments);
}

#include "widget_tests.moc"
