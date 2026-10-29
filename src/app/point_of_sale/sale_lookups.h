#pragma once

#include <string>

class QWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
void show_sales_today(QWidget* owner, TradingStore& store);
void show_contacts(QWidget* owner, TradingStore& store, const std::string& customer_code);
void show_stock_usage(QWidget* owner, TradingStore& store, const std::string& part);
}
