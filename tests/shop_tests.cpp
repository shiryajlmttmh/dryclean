#include <QtTest>
#include <fstream>
#include <sstream>

#include "exceptions/exceptions.h"
#include "utils/normalize.h"
#include "security/password.h"
#include "shop_fixture.h"

namespace {

constexpr auto kOpeningDay = std::chrono::sys_days(std::chrono::year(2026) / std::chrono::June / 1);
constexpr TimePoint kOrderTime = kOpeningDay + std::chrono::hours(9);
constexpr Hours kOverdueDelay = 72.0;
constexpr double kRestockAmount = 4.0;
constexpr double kStockWriteOff = 2.0;
constexpr char kUpdatedPhone[] = "+375331234567";
constexpr char kFormattedPhone[] = "+375 (29) 123-45-67";

class ShopTests : public QObject {
    Q_OBJECT

private slots:
    void manages_people_equipment_and_stock();
    void saves_operation_history();
    void validates_operation_records();
    void changes_accepted_order_items();
    void accepts_plans_completes_and_issues_orders();
    void reports_missing_resources_and_stale_plans();
    void separates_incompatible_items_and_respects_stock();
    void restores_the_previous_snapshot();
    void validates_normalization_and_records();
    void quotes_specialized_services();
};

void ShopTests::manages_people_equipment_and_stock() {
    ShopFixture fixture;
    auto& shop = fixture.shop;
    QVERIFY(!shop.needs_password_setup());
    QCOMPARE(shop.authenticate(" test-admin ", kTestPassword).id(), fixture.admin);
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.authenticate(kAdminLogin, "incorrect-password"));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.initialize_admin(kAdminLogin, kTestPassword));
    QVERIFY(!shop.employee_removal_block(fixture.admin, fixture.admin).empty());

    const Id employee = shop.add_employee(test_employee("reception", EmployeeRole::Receptionist), fixture.admin);
    const Id machine = fixture.add_machine();
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.service_machine(machine, employee, kOrderTime));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.require_permission(employee, Permission::ManageStock));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.register_client("Анна", "123", 0.0, fixture.admin));
    const Id client = fixture.add_client();
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, fixture.add_client());
    QCOMPARE(shop.search_clients("АННА").size(), std::size_t{1});
    const auto* found = shop.find_client_by_phone(kFormattedPhone);
    QVERIFY(found);
    QCOMPARE(found->id(), client);
    Client updated = shop.clients().get(client);
    updated.set_name("Анна Новая");
    updated.set_phone(kUpdatedPhone);
    shop.update_client(updated, employee);
    QCOMPARE(shop.clients().get(client).name(), std::string("Анна Новая"));
    QVERIFY(shop.client_orders(client).empty());
    shop.remove_client(client, fixture.admin);
    QVERIFY(shop.clients().empty());

    Employee modified = shop.employees().get(employee);
    modified.set_name("Оператор");
    modified.set_role(EmployeeRole::Operator);
    shop.update_employee(modified, fixture.admin);
    shop.require_permission(employee, Permission::BuildPlan);
    shop.require_permission(employee, Permission::ServiceMachines);
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.require_permission(employee, Permission::ManageStaff));
    shop.remove_employee(employee, fixture.admin);

    Machine upgraded = shop.machines().get(machine);
    upgraded.set_maintenance_interval(kMaintenanceInterval + kOverdueDelay);
    shop.update_machine(upgraded, fixture.admin);
    QVERIFY(shop.can_service_machine(machine, kOrderTime));
    shop.service_machine(machine, fixture.admin, kOrderTime);
    shop.remove_machine(machine, fixture.admin);
    QVERIFY(shop.machines().empty());

    const Id material = fixture.add_material();
    Material updated_material = shop.materials().get(material);
    updated_material.set_name("Чистящий состав");
    updated_material.set_services({ServiceType::DryCleaning, ServiceType::WetCleaning});
    shop.update_material(updated_material, fixture.admin);
    shop.restock_material(material, kRestockAmount, fixture.admin, kOrderTime);
    shop.write_off_material(material, kStockWriteOff, fixture.admin, kOrderTime);
    QCOMPARE(shop.materials().get(material).stock(), kMaterialStock + kRestockAmount - kStockWriteOff);
    QCOMPARE(shop.find_materials("ЧИСТЯЩИЙ", MaterialOrder::ByName).size(), std::size_t{1});
    QVERIFY(shop.find_materials("несуществующий", MaterialOrder::ByStock).empty());
    QVERIFY_THROWS_EXCEPTION(OutOfStockException, shop.write_off_material(material, kMaterialStock + kRestockAmount,
                                                                          fixture.admin, kOrderTime));
    shop.remove_material(material, fixture.admin);
    shop.save_all();
    QVERIFY(!shop.is_dirty());
    shop.load_all();
    QVERIFY(shop.materials().empty());
}

void ShopTests::saves_operation_history() {
    ShopFixture fixture;
    auto& shop = fixture.shop;
    const Id technician = shop.add_employee(test_employee("technician", EmployeeRole::Administrator), fixture.admin);
    const Id worker = shop.add_employee(test_employee("worker", EmployeeRole::Operator), fixture.admin);
    const Id machine = fixture.add_machine();
    const Id material = fixture.add_material();
    shop.service_machine(machine, technician, kOrderTime);
    shop.restock_material(material, kRestockAmount, worker, kOrderTime);
    shop.write_off_material(material, kStockWriteOff, fixture.admin, kOrderTime);
    QVERIFY_THROWS_EXCEPTION(OutOfStockException, shop.write_off_material(material, kMaterialStock + kRestockAmount,
                                                                        worker, kOrderTime));
    QVERIFY(!shop.employee_removal_block(technician, fixture.admin).empty());
    QVERIFY(!shop.employee_removal_block(worker, fixture.admin).empty());
    shop.save_all();
    shop.load_all();
    const auto& maintenance = shop.machines().get(machine).maintenance_history();
    QCOMPARE(maintenance.size(), std::size_t{1});
    QCOMPARE(maintenance.front().employee_id(), technician);
    QVERIFY(maintenance.front().timestamp() == kOrderTime);
    const auto& history = shop.materials().get(material).stock_history();
    QCOMPARE(history.size(), std::size_t{2});
    QCOMPARE(history.front().employee_id(), worker);
    QCOMPARE(history.front().change(), kRestockAmount);
    QCOMPARE(history.back().change(), -kStockWriteOff);
    QVERIFY(!history.back().from_plan());
}

void ShopTests::validates_operation_records() {
    ShopFixture fixture;
    const Id material = fixture.add_material();
    const Id machine = fixture.add_machine();
    const auto rejects_truncated_record = [](const auto& value) {
        std::ostringstream stream;
        stream << value;
        const auto line = stream.str();
        std::istringstream input(line.substr(0, line.rfind(' ')));
        auto restored = value;
        return !(input >> restored);
    };
    QVERIFY(rejects_truncated_record(fixture.shop.machines().get(machine)));
    QVERIFY(rejects_truncated_record(fixture.shop.materials().get(material)));
    Batch batch({1}, machine, ServiceType::DryCleaning, kItemWeight, kItemWeight / kMachineCapacity,
                kOrderTime, add_hours(kOrderTime, 1.0), fixture.admin, kOrderTime);
    QVERIFY(rejects_truncated_record(batch));

    const MaintenanceRecord maintenance(fixture.admin, kOrderTime);
    const StockRecord stock(fixture.admin, kOrderTime, -kStockWriteOff, true);
    QVERIFY(rejects_truncated_record(maintenance));
    QVERIFY(rejects_truncated_record(stock));
    std::stringstream records;
    records << maintenance << '\n' << stock;
    MaintenanceRecord saved_maintenance;
    StockRecord saved_stock;
    QVERIFY(records >> saved_maintenance >> saved_stock);
    QVERIFY(saved_maintenance == maintenance);
    QVERIFY(saved_stock == stock);
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, MaintenanceRecord(0, kOrderTime));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, StockRecord(0, kOrderTime, kRestockAmount, false));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, StockRecord(fixture.admin, kOrderTime, 0.0, false));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, StockRecord(fixture.admin, kOrderTime, kRestockAmount, true));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, batch.start(fixture.admin, add_hours(kOrderTime, -1.0)));
    QVERIFY(!batch.started_at());
}

void ShopTests::changes_accepted_order_items() {
    ShopFixture fixture;
    auto& shop = fixture.shop;
    const Id client = fixture.add_client();
    const OrderDraft draft{client, {test_item()}, true};
    const Id order = shop.accept_order(draft, fixture.admin, kOrderTime);
    const Id first = shop.orders().get(order).item_ids().front();
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.remove_item(first, fixture.admin));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.add_item(order, shop.items().get(first), fixture.admin));

    const Id second = shop.add_item(order, test_item(), fixture.admin);
    const auto quote = shop.quote_order({client, {test_item(), test_item()}, true}, kOrderTime);
    QCOMPARE(shop.orders().get(order).total_cost(), quote.total_cost);
    QCOMPARE(shop.orders().get(order).deadline(), quote.deadline);
    shop.remove_item(first, fixture.admin);
    QVERIFY(!shop.items().find_by_id(first));
    QCOMPARE(shop.orders().get(order).total_cost(), shop.quote_order(draft, kOrderTime).total_cost);
    const Id third = shop.add_item(order, test_item(), fixture.admin);
    shop.save_all();
    shop.load_all();
    QCOMPARE(shop.items().get(second).tag(), Item::make_tag(order, 2));
    QCOMPARE(shop.items().get(third).tag(), Item::make_tag(order, 3));
    QCOMPARE(shop.orders().get(order).item_ids(), (std::vector<Id>{second, third}));
}

void ShopTests::accepts_plans_completes_and_issues_orders() {
    ShopFixture fixture;
    auto& shop = fixture.shop;
    const Id client = fixture.add_client();
    const Id material = fixture.add_material({ServiceType::DryCleaning, ServiceType::WetCleaning});
    const Id dryer = fixture.add_machine();
    const Id washer = fixture.add_machine(ServiceType::WetCleaning);
    auto coat = test_item();
    coat.set_services({ServiceType::DryCleaning, ServiceType::WetCleaning});
    const OrderDraft draft{client, {coat, test_item()}, true};

    const OrderQuote quote = shop.quote_order(draft, kOrderTime);
    QVERIFY(quote.total_cost > 0.0);
    QCOMPARE(quote.discount, kTestDiscount);
    const Id order = shop.accept_order(draft, fixture.admin, kOrderTime);
    const Id removed_order = shop.accept_order({client, {test_item()}, false}, fixture.admin, kOrderTime);
    shop.remove_order(removed_order, fixture.admin);
    QCOMPARE(shop.client_orders(client).size(), std::size_t{1});
    QVERIFY(!shop.can_remove_client(client));
    QCOMPARE(shop.calculate_order_cost(order), quote.total_cost);
    const Id item_id = shop.orders().get(order).item_ids().front();
    auto updated = shop.items().get(item_id);
    updated.set_condition_notes("Проверить шов");
    shop.update_item(updated, fixture.admin);
    QCOMPARE(shop.items().get(item_id).condition_notes(), updated.condition_notes());
    QCOMPARE(shop.items().get(item_id).tag(), Item::make_tag(order, 1));
    QCOMPARE(shop.find_overdue_orders(add_hours(quote.deadline, kOverdueDelay)).size(), std::size_t{1});
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.issue_order(order, fixture.admin, kOrderTime));

    const Plan first = shop.build_plan(kOrderTime, fixture.admin);
    QCOMPARE(first.batches.size(), std::size_t{1});
    QCOMPARE(first.batches.front().machine_id, dryer);
    shop.validate_plan(first, kOrderTime);
    const auto first_batches = shop.confirm_plan(first, fixture.admin, kOrderTime);
    const auto first_id = first_batches.front();
    QVERIFY(!shop.can_remove_machine(dryer));
    QVERIFY(!shop.is_order_editable(order));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.remove_item(item_id, fixture.admin));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.add_item(order, test_item(), fixture.admin));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.change_order_status(order, OrderStatus::Ready, fixture.admin,
                                                                            kOrderTime));
    shop.start_batch(first_id, fixture.admin, kOrderTime);
    const auto first_end = shop.batches().get(first_id).planned_ready_at();
    QCOMPARE(shop.forecast_at(first_end).batches.at(first_id).status, BatchStatus::AwaitingConfirmation);
    QVERIFY(!shop.can_service_machine(dryer, first_end));
    shop.complete_batch(first_id, fixture.admin, first_end);

    const Plan second = shop.build_plan(first_end, fixture.admin);
    QCOMPARE(second.batches.size(), std::size_t{1});
    QCOMPARE(second.batches.front().machine_id, washer);
    const Id second_id = shop.confirm_plan(second, fixture.admin, first_end).front();
    shop.start_batch(second_id, fixture.admin, first_end);
    const auto second_end = shop.batches().get(second_id).planned_ready_at();
    QVERIFY(shop.forecast_at(first_end).orders.at(order).ready_at.has_value());
    shop.complete_batch(second_id, fixture.admin, second_end);
    QVERIFY(shop.order_processing_completed_at(order).has_value());
    shop.change_order_status(order, OrderStatus::Ready, fixture.admin, second_end);
    shop.issue_order(order, fixture.admin, second_end);
    QCOMPARE(shop.orders_by_status(OrderStatus::Issued).front().id(), order);
    QVERIFY(shop.materials().get(material).stock() < kMaterialStock);
    shop.save_all();
    shop.load_all();
    QCOMPARE(shop.orders().get(order).history().size(), std::size_t{4});
    QCOMPARE(shop.items().get(item_id).completed_batches().size(), std::size_t{2});
    QVERIFY(shop.batches().get(first_id).created_at() == kOrderTime);
    const auto& history = shop.materials().get(material).stock_history();
    QCOMPARE(history.size(), std::size_t{2});
    QVERIFY(history.front().from_plan());
    QCOMPARE(history.front().employee_id(), fixture.admin);
    QCOMPARE(history.front().change(), -2.0 * kMaterialConsumption * kItemWeight);
}

void ShopTests::reports_missing_resources_and_stale_plans() {
    ShopFixture fixture;
    auto& shop = fixture.shop;
    const Id client = fixture.add_client();
    const auto order = shop.accept_order({client, {test_item()}, false}, fixture.admin, kOrderTime);
    QCOMPARE(shop.collect_plan_items(kOrderTime).front().order_id, order);
    const auto unsupported = shop.build_plan(kOrderTime, fixture.admin);
    QVERIFY(unsupported.batches.empty());
    QCOMPARE(unsupported.unplaced.size(), std::size_t{1});
    fixture.add_machine();
    fixture.add_material();
    QVERIFY(!shop.plan_freshness_block(unsupported, kOrderTime).empty());
    QVERIFY_THROWS_EXCEPTION(PlanningException, shop.validate_plan(unsupported, kOrderTime));
    Plan changed = shop.build_plan(kOrderTime, fixture.admin);
    changed.batches.front().item_ids.clear();
    QVERIFY_THROWS_EXCEPTION(PlanningException, shop.validate_plan(changed, kOrderTime));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.load_all());
}

void ShopTests::separates_incompatible_items_and_respects_stock() {
    ShopFixture fixture;
    auto& shop = fixture.shop;
    const Id client = fixture.add_client();
    const Id machine = fixture.add_machine();
    const Id material = fixture.add_material();
    auto dark = test_item();
    dark.set_color("чёрный");
    dark.set_weight_kg(kMachineCapacity);
    const auto order = shop.accept_order({client, {test_item(), dark}, false}, fixture.admin, kOrderTime);
    const auto plan = shop.build_plan(kOrderTime, fixture.admin);
    QCOMPARE(plan.batches.size(), std::size_t{2});
    QCOMPARE(plan.batches.front().machine_id, machine);
    QCOMPARE(plan.batches.back().machine_id, machine);
    QVERIFY(plan.batches.front().planned_ready_at <= plan.batches.back().planned_start_at);
    QVERIFY(!plan.conflicts.front().second.empty());

    Plan too_heavy = plan;
    too_heavy.batches.front().total_weight_kg += kMachineCapacity;
    QVERIFY_THROWS_EXCEPTION(PlanningException, shop.validate_plan(too_heavy, kOrderTime));
    Plan duplicated = plan;
    duplicated.batches.back().item_ids = duplicated.batches.front().item_ids;
    QVERIFY_THROWS_EXCEPTION(PlanningException, shop.validate_plan(duplicated, kOrderTime));
    Plan wrong_schedule = plan;
    wrong_schedule.batches.back().planned_ready_at = add_hours(wrong_schedule.batches.back().planned_ready_at, kOverdueDelay);
    QVERIFY_THROWS_EXCEPTION(PlanningException, shop.validate_plan(wrong_schedule, kOrderTime));

    shop.write_off_material(material, kMaterialStock, fixture.admin, kOrderTime);
    const auto unavailable = shop.build_plan(kOrderTime, fixture.admin);
    QVERIFY(unavailable.batches.empty());
    QCOMPARE(unavailable.unplaced.size(), std::size_t{2});
    QCOMPARE(shop.orders().get(order).status(), OrderStatus::Accepted);
}

void ShopTests::restores_the_previous_snapshot() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto root = qt_convert::path(directory.path());
    Id client = 0;
    {
        DryCleaningShop shop(root);
        shop.load_all();
        const Id admin = shop.initialize_admin(kAdminLogin, kTestPassword);
        client = shop.register_client("Анна", kUpdatedPhone, 0.0, admin);
        shop.save_all();
        shop.remove_client(client, admin);
        shop.save_all();
        QVERIFY_THROWS_EXCEPTION(StorageException, Storage{root});
    }

    {
        Storage storage(root);
        const auto newest = storage.current_generation();
        QVERIFY(newest.has_value());
        std::ofstream damaged(storage.generation_path(*newest) / "clients.txt", std::ios::trunc);
        QVERIFY(damaged.good());
    }
    DryCleaningShop shop(root);
    QVERIFY_THROWS_EXCEPTION(DataCorruptionException, shop.load_all());
    const auto previous = shop.find_recovery_snapshot();
    QVERIFY(previous.has_value());
    QVERIFY(std::filesystem::exists(shop.restore_snapshot(previous->generation)));
    QCOMPARE(shop.clients().get(client).phone(), normalize_phone(kUpdatedPhone));
}

void ShopTests::validates_normalization_and_records() {
    QCOMPARE(to_lower_text("ЁЛКА ABC"), std::string("ёлка abc"));
    QCOMPARE(normalize_text("  Анна\t  Иванова  "), std::string("Анна   Иванова"));
    QCOMPARE(normalize_phone(kFormattedPhone), std::string("375291234567"));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, normalize_phone("oops"));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, password::hash("short"));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, password::hash("        "));

    Item item = test_item();
    item.set_id(1);
    item.set_order_id(1);
    item.set_tag(Item::make_tag(item.order_id(), 1));
    const Item::Defect defect{StainClass::Hard, "Кофе", "Рукав", 2.0};
    item.add_defect(defect);
    QVERIFY(defect.surcharge() > 0.0);
    std::stringstream storage;
    storage << item;
    Item recovered;
    QVERIFY(storage >> recovered);
    QCOMPARE(recovered.defects().front(), defect);
    recovered.remove_defect(0);
    QVERIFY(recovered.defects().empty());
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, recovered.remove_defect(0));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, Item::make_tag(0, 1));
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, Item::make_tag(1, 0));
}

void ShopTests::quotes_specialized_services() {
    ShopFixture fixture;
    auto& shop = fixture.shop;
    const Id client = fixture.add_client();
    const auto finish = test_item();
    auto stained = test_item();
    stained.add_defect({StainClass::Special, "Краска", "", 4.0});
    stained.set_services({ServiceType::StainRemoval});
    for (ServiceType cleaning : {ServiceType::DryCleaning, ServiceType::WetCleaning, ServiceType::Leather}) {
        QVERIFY_THROWS_EXCEPTION(InvalidInputException, stained.set_services({cleaning, ServiceType::StainRemoval}));
        QVERIFY_THROWS_EXCEPTION(InvalidInputException, stained.set_services({ServiceType::StainRemoval, cleaning}));
    }
    const auto stain_quote = shop.quote_order({client, {stained}, false}, kOrderTime);
    QCOMPARE(stain_quote.total_cost, 31.5); // (15 за услугу + 20 за пятно) со скидкой 10 %.
    const auto combined = shop.quote_order({client, {finish, stained}, false}, kOrderTime);
    QCOMPARE(combined.total_cost, 90.0);
    QVERIFY(combined.nominal_hours > stain_quote.nominal_hours);

    auto leather = test_item();
    leather.set_material("кожа");
    QVERIFY_THROWS_EXCEPTION(InvalidInputException, shop.quote_order({client, {leather}, false}, kOrderTime));
    leather.set_services({ServiceType::Leather});
    const auto normal = shop.quote_order({client, {leather}, false}, kOrderTime);
    leather.add_defect({StainClass::Light, "Пятно", "", 2.0});
    leather.set_soil_level(SoilLevel::Heavy);
    const auto urgent = shop.quote_order({client, {leather}, true}, kOrderTime);
    QVERIFY(urgent.total_cost > normal.total_cost);
    QVERIFY(urgent.deadline < normal.deadline);
    QVERIFY(shop.service(ServiceType::Leather).calculate_processing(leather, true) > 0.0);
    QVERIFY(shop.service(ServiceType::StainRemoval).calculate_processing(stained, false) > 0.0);
}

}

int run_shop_tests(const QStringList& arguments) {
    ShopTests tests;
    return QTest::qExec(&tests, arguments);
}

#include "shop_tests.moc"
