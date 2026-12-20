#pragma once

#include "domain/types.h"

class QWidget;
class DryCleaningShop;

void show_client_history(QWidget* parent, const DryCleaningShop& shop, Id id);
void show_order_events(QWidget* parent, const DryCleaningShop& shop, Id id);
void show_batch_history(QWidget* parent, const DryCleaningShop& shop, Id id);
void show_maintenance_history(QWidget* parent, const DryCleaningShop& shop, Id id);
void show_stock_history(QWidget* parent, const DryCleaningShop& shop, Id id);
