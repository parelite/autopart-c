#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <string>
#include <vector>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class SearchInput;

class OrderBook : public Window {
public:
    OrderBook(TradingStore& store, const std::string& customer, const std::string& number);

private:
    TradingStore& store_;
    std::string customer_;
    std::vector<OrderSummary> orders_;
    SearchInput* search_;
    QComboBox* view_;
    QLabel* customer_note_;
    QPushButton* clear_customer_;
    QTableWidget* list_;
    QLabel* detail_title_;
    QTableWidget* lines_;
    QPushButton* cancel_;
    QLabel* count_;
    QPushButton* receive_;

    void build_filters(QVBoxLayout* layout);
    void build_orders(QVBoxLayout* layout);
    void build_lines(QVBoxLayout* layout);
    void build_actions(QVBoxLayout* layout);
    void connect_filters();

    bool is_incoming() const;
    std::string selected_number() const;
    int order_row(const std::string& number) const;

    void show_order(const std::string& number);
    void show_all_customers();
    bool move_to_list(int key);
    void refresh();
    QStringList row_values(const OrderSummary& order) const;
    void show_selected_order();
    void show_lines(const Order& order);
    void clear_lines();

    void start_order();
    void receive();
    void cancel();
};
}
