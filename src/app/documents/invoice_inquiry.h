#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <optional>

class QHBoxLayout;
class QLineEdit;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class InvoiceInquiry : public Window {
public:
    InvoiceInquiry(TradingStore& store, const std::string& number);

private:
    enum Direction { newer = -1, older = 1 };

    TradingStore& store_;
    std::optional<Document> document_;
    QLineEdit* number_;

    void load(const std::string& number);

    void build();
    void build_lookup(QVBoxLayout* layout);
    void build_header(QVBoxLayout* layout);
    void build_lines(QVBoxLayout* layout);
    void build_notes(QHBoxLayout* layout);
    void build_totals(QHBoxLayout* layout);
    void build_actions(QVBoxLayout* layout);

    void step(Direction direction);
    void find_document();
    void open_ledger();
    void create_credit_note();
    void take_payment();
    void open_printable();
};
}
