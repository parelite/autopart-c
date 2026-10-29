#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <vector>

class QGridLayout;
class QLineEdit;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class ReceiveOrder : public Window {
public:
    ReceiveOrder(QWidget* owner, TradingStore& store, const Order& order);

private:
    TradingStore& store_;
    Order order_;
    std::vector<QLineEdit*> quantities_;

    void build_description(QVBoxLayout* layout);
    void build_lines(QVBoxLayout* layout);
    void add_headings(QGridLayout* grid);
    void add_line(QGridLayout* grid, const OrderLine& line);
    void build_hint(QVBoxLayout* layout);
    void build_actions(QVBoxLayout* layout);

    bool is_from_supplier() const;
    void focus_first_due();
    void clear_quantities();
    void submit();
};
}
