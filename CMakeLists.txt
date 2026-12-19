cmake_minimum_required(VERSION 3.21)
project(dryclean LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(core STATIC
    src/security/password.cpp
    src/domain/types.cpp
    src/algorithms/pricing.cpp
    src/services/services.cpp
    src/exceptions/shop_exception.cpp
    src/exceptions/invalid_input_exception.cpp
    src/exceptions/file_format_exception.cpp
    src/exceptions/out_of_stock_exception.cpp
    src/exceptions/planning_exception.cpp
    src/exceptions/integrity_exception.cpp
    src/exceptions/storage_exception.cpp
    src/utils/normalize.cpp
    src/storage/record_io.cpp
    src/domain/client.cpp
    src/domain/employee.cpp
    src/domain/material.cpp
    src/domain/machine.cpp
    src/domain/item.cpp
    src/domain/suggestion.cpp
    src/services/validation.cpp
    src/domain/status_record.cpp
    src/domain/maintenance_record.cpp
    src/domain/stock_record.cpp
    src/domain/order.cpp
    src/domain/batch.cpp
    src/storage/storage.cpp
    src/services/rules.cpp
    src/algorithms/batch_planner.cpp
    src/services/shop.cpp
    src/utils/display.cpp
)
target_include_directories(core PUBLIC include)
if(WIN32)
    target_link_libraries(core PRIVATE bcrypt)
else()
    find_package(OpenSSL REQUIRED COMPONENTS Crypto)
    target_link_libraries(core PRIVATE OpenSSL::Crypto)
endif()

add_library(gui OBJECT
    src/gui/login_dialog.cpp
    src/gui/startup.cpp
    src/gui/main_window.cpp
    src/gui/history_dialog.cpp
    src/gui/client_dialog.cpp
    src/gui/item_dialog.cpp
    src/gui/order_dialog.cpp
    src/gui/order_items_dialog.cpp
    src/gui/table_utils.cpp
    src/gui/helpers.cpp
    src/gui/control_style.cpp
    src/gui/suggestions.cpp
    src/gui/planning_tab.cpp
    src/gui/batches_tab.cpp
    src/gui/apply_dialog.cpp
    src/gui/material_dialog.cpp
    src/gui/machine_dialog.cpp
    src/gui/employee_dialog.cpp
    src/gui/table_tab.cpp
    src/gui/materials_tab.cpp
    src/gui/machines_tab.cpp
    src/gui/employees_tab.cpp
    include/gui/login_dialog.h
    include/gui/startup.h
    include/gui/main_window.h
    include/gui/history_dialog.h
    include/gui/client_dialog.h
    include/gui/item_dialog.h
    include/gui/order_dialog.h
    include/gui/order_items_dialog.h
    include/gui/table_utils.h
    include/gui/enum_combo.h
    include/gui/helpers.h
    include/gui/control_style.h
    include/gui/planning_tab.h
    include/gui/batches_tab.h
    include/gui/apply_dialog.h
    include/gui/material_dialog.h
    include/gui/machine_dialog.h
    include/gui/employee_dialog.h
    include/gui/table_tab.h
    include/gui/materials_tab.h
    include/gui/machines_tab.h
    include/gui/employees_tab.h
    include/gui/qt_convert.h
)
target_link_libraries(gui PUBLIC core Qt6::Widgets)

add_executable(dryclean src/main.cpp)
target_link_libraries(dryclean PRIVATE gui)

if(WIN32)
    set_target_properties(dryclean PROPERTIES WIN32_EXECUTABLE ON)

    find_program(WINDEPLOYQT windeployqt HINTS "${CMAKE_PREFIX_PATH}/bin")
    if(WINDEPLOYQT)
        add_custom_command(TARGET dryclean POST_BUILD
            COMMAND "${WINDEPLOYQT}" "$<TARGET_FILE:dryclean>")
    endif()
endif()

option(DRYCLEAN_BUILD_TESTS "Build the Dryclean test suite" OFF)
if(DRYCLEAN_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(dryclean_tests
        tests/main.cpp
        tests/shop_tests.cpp
        tests/widget_tests.cpp
    )
    target_link_libraries(dryclean_tests PRIVATE gui Qt6::Test)
    set_target_properties(dryclean_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tests")
    if(MSVC)
        target_link_options(dryclean_tests PRIVATE /PROFILE)
    endif()
    add_test(NAME shop_tests COMMAND dryclean_tests shop)
    add_test(NAME widget_tests COMMAND dryclean_tests widgets)
    set_tests_properties(shop_tests widget_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
endif()
