#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <optional>
#include <string>

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class OrderParts;

class OrderEntry : public Window {
public:
    OrderEntry(QWidget* owner, TradingStore& store, const std::string& part, const std::string& customer);

    const std::string& placed_number() const { return placed_number_; }

private:
    TradingStore& store_;
    // One key for the window's lifetime, so a retry after an error cannot place the order twice.
    const std::string request_id_ = request_key();
    std::string placed_number_;
    QComboBox* kind_;
    QLineEdit* supplier_;
    QLabel* supplier_name_;
    QWidget* supplier_field_;
    QPushButton* find_supplier_;
    QComboBox* branch_;
    QWidget* branch_field_;
    QLineEdit* reference_;
    QLineEdit* due_;
    QLineEdit* customer_;
    OrderParts* parts_;
    QLineEdit* comments_;
    QLabel* summary_;

    void build_header(QVBoxLayout* layout, const std::string& customer);
    void build_source_controls(QWidget* header);
    void build_detail_controls(QWidget* header, const std::string& customer);
    void place_header_fields(QGridLayout* grid);
    void build_actions(QVBoxLayout* layout);
    void connect_header();

    bool is_from_supplier() const;
    std::string source_code() const;
    void show_source();
    void show_supplier();
    void find();
    void find_supplier();
    void use_supplier(const std::optional<std::string>& code);
    Order entered_order() const;
    void place();
};
}
