#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <string>
#include <vector>

class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class CustomerMaintenance : public Window {
public:
    CustomerMaintenance(TradingStore& store, const std::string& code);

private:
    TradingStore& store_;
    std::vector<QLineEdit*> fields_;
    QComboBox* account_type_;
    QLineEdit* credit_limit_;
    QComboBox* home_branch_;
    QPlainTextEdit* notes_;

    void show_customer(const std::string& code);
    void build_details(QVBoxLayout* layout, const Customer& customer);
    void build_account(QVBoxLayout* layout, const Customer& customer);
    QComboBox* branch_choice(QWidget* parent, const std::string& selected_code);

    Customer saved_customer(const std::string& code);
    std::string entered(int field_index) const;
    void save();
    void find();
};
}
