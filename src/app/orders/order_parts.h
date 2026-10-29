#pragma once

#include "sales/sale.h"

#include <QObject>

#include <functional>
#include <optional>
#include <string>
#include <vector>

class QLabel;
class QLineEdit;
class QTableWidget;
class QVBoxLayout;
class QWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class OrderParts : public QObject {
public:
    OrderParts(QWidget* page, TradingStore& store, const std::string& part, std::function<void()> changed);

    QWidget* section() const { return section_; }

    const std::vector<OrderLine>& lines() const { return lines_; }

    QString summary() const;

    void supply_from_supplier();
    void supply_from_branch(const std::string& code);
    void focus_part();
    void find_part();
    void add_typed_part();

private:
    TradingStore& store_;
    std::function<void()> changed_;
    std::vector<OrderLine> lines_;
    std::optional<std::string> supplying_branch_;
    QWidget* section_;
    QLineEdit* part_;
    QLineEdit* quantity_;
    QLineEdit* cost_;
    QWidget* cost_field_;
    QTableWidget* list_;

    void build_entry(QVBoxLayout* layout, const std::string& part);
    void build_list(QVBoxLayout* layout);
    void connect_entry();

    void show_supply();
    void use_part(const std::optional<std::string>& number);
    void prefill_cost();
    Money entered_cost() const;
    void add_line();
    void remove_line();
    void refresh();
    QStringList row_values(const OrderLine& line);
    int stock_at_supplying_branch(const std::string& part);
};
}
