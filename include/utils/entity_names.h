#pragma once

#include "domain/batch.h"
#include "domain/client.h"
#include "domain/employee.h"
#include "domain/item.h"
#include "domain/machine.h"
#include "domain/material.h"
#include "domain/order.h"
#include "domain/suggestion.h"

template <class T>
struct EntityName;

template <>
struct EntityName<Client> {
    static constexpr const char* value = "clients";
};

template <>
struct EntityName<Item> {
    static constexpr const char* value = "items";
};

template <>
struct EntityName<Order> {
    static constexpr const char* value = "orders";
};

template <>
struct EntityName<Batch> {
    static constexpr const char* value = "batches";
};

template <>
struct EntityName<Material> {
    static constexpr const char* value = "materials";
};

template <>
struct EntityName<Employee> {
    static constexpr const char* value = "employees";
};

template <>
struct EntityName<Machine> {
    static constexpr const char* value = "machines";
};

template <>
struct EntityName<Suggestion> {
    static constexpr const char* value = "suggestions";
};
