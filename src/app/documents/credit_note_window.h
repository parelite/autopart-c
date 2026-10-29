#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <optional>
#include <vector>

class QComboBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class CreditNoteWindow : public Window {
public:
    CreditNoteWindow(TradingStore& store, const std::string& invoice_number);

private:
    TradingStore& store_;
    std::string request_id_ = request_key();
    std::optional<Document> invoice_;
    std::vector<CreditSelection> selections_;
    QLineEdit* invoice_number_;
    QLineEdit* customer_;
    QTableWidget* lines_;
    QLineEdit* quantity_;
    QComboBox* reason_;
    QPlainTextEdit* comments_;
    QLabel* totals_;
    QLabel* status_;
    QPushButton* post_button_;

    void build_invoice(QVBoxLayout* layout, const std::string& invoice_number);
    void build_lines(QVBoxLayout* layout);
    void build_selection(QVBoxLayout* layout);
    void build_summary(QVBoxLayout* layout);
    void build_actions(QVBoxLayout* layout);

    void find_invoice();
    void load_invoice();
    void apply_line();
    void remove_line();
    void post_credit_note();

    void refresh();
    void show_lines();
    void show_totals();
    CreditSelection selection_for(int line_number) const;
};
}
