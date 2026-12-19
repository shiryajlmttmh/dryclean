#pragma once

#include <QTemporaryDir>
#include <stdexcept>
#include <utility>

#include "utils/display.h"
#include "gui/qt_convert.h"
#include "services/item_catalog.h"
#include "services/shop.h"

inline constexpr char kTestPassword[] = "dryclean-test-password";
inline constexpr char kAdminLogin[] = "test-admin";
inline constexpr double kTestDiscount = 0.1;
inline constexpr double kItemWeight = 1.5;
inline constexpr double kMachineCapacity = 8.0;
inline constexpr Hours kMaintenanceInterval = 100.0;
inline constexpr double kMaterialStock = 20.0;
inline constexpr double kMaterialConsumption = 0.2;

inline Item test_item() {
    return Item("Пальто", std::string(kItemMaterials.front().name), std::string(kItemColors.front().name),
                kItemWeight, SoilLevel::Light);
}

inline Employee test_employee(std::string login, EmployeeRole role) {
    Employee employee("Сотрудник", std::move(login), role);
    employee.set_password(kTestPassword);
    return employee;
}

struct ShopFixture {
    QTemporaryDir directory;
    std::filesystem::path path = qt_convert::path(directory.path());
    DryCleaningShop shop{path};
    Id admin;

    ShopFixture() {
        if (!directory.isValid()) throw std::runtime_error("Не удалось создать временное хранилище");
        shop.load_all();
        admin = shop.initialize_admin(kAdminLogin, kTestPassword);
    }

    Id add_client() { return shop.register_client("Анна", "+375291234567", kTestDiscount, admin); }

    Id add_machine(ServiceType service = ServiceType::DryCleaning) {
        return shop.add_machine(Machine(display_name(service), service, kMachineCapacity, kMaintenanceInterval), admin);
    }

    Id add_material(std::set<ServiceType> services = {ServiceType::DryCleaning}) {
        return shop.add_material(Material("Раствор", "л", kMaterialStock, kMaterialConsumption, std::move(services)),
                                 admin);
    }
};
