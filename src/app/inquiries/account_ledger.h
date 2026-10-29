#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <string>
#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class DateRange;

class AccountLedger : public Window {
public:
    AccountLedger(TradingStore& store, const std::string& customer_code);

private:
    TradingStore& store_;
    std::string customer_code_;
    std::vector<LedgerEntry> visible_entries_;
    QLineEdit* account_;
    QLabel* balance_;
    DateRange* dates_;
    QComboBox* type_;
    QCheckBox* include_settled_;
    QTableWidget* entries_;
    QLabel* count_;
    QPushButton* receive_payment_;
    QPushButton* open_document_;

    void build();
    void build_customer(QVBoxLayout* layout);
    void build_filters(QVBoxLayout* layout);
    void build_entries(QVBoxLayout* layout);
    void build_actions(QVBoxLayout* layout);

    void find_customer();
    void switch_account();
    void reset_filters();
    bool passes_filters(const LedgerEntry& entry) const;
    void refresh();
    void enable_actions();
    void open_document();
    void take_account_payment();
    void export_entries();
};
}
