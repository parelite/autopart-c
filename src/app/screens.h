#pragma once

#include "sales/sale.h"
#include "style/data_table.h"

#include <optional>
#include <string>
#include <vector>

namespace autopart {
class TradingStore;
}

namespace autopart::app {
int choose_row(
    QWidget* owner,
    const QString& title,
    const std::vector<Column>& columns,
    const std::vector<QStringList>& values,
    const QString& search = {}
);
std::optional<std::string>
choose_customer(QWidget* owner, TradingStore& store, const std::string& search = "");
std::optional<std::string> choose_part(QWidget* owner, TradingStore& store, const std::string& search = "");
std::optional<std::string>
choose_operator(QWidget* owner, TradingStore& store, const std::string& search = "");
std::optional<std::string>
choose_document(QWidget* owner, TradingStore& store, const std::string& customer = "");
std::optional<SaleDraft> choose_draft(QWidget* owner, TradingStore& store, const std::string& kind);
std::optional<std::string> choose_branch(QWidget* owner, TradingStore& store);
std::optional<std::string>
choose_supplier(QWidget* owner, TradingStore& store, const std::string& search = "");
std::optional<std::string> resolve_customer(QWidget* owner, TradingStore& store, const std::string& typed);
std::optional<std::string> resolve_part(QWidget* owner, TradingStore& store, const std::string& typed);
std::optional<std::string> resolve_operator(QWidget* owner, TradingStore& store, const std::string& typed);
std::optional<std::string> resolve_supplier(QWidget* owner, TradingStore& store, const std::string& typed);

void invoice_inquiry(QWidget* owner, TradingStore& store, const std::string& number = "");
void bin_card(QWidget* owner, TradingStore& store, const std::string& part = "DENPAD001");
void account_ledger(QWidget* owner, TradingStore& store, const std::string& customer = "A010");
void credit_notes(QWidget* owner, TradingStore& store, const std::string& invoice = "");
void customer_maintenance(QWidget* owner, TradingStore& store, const std::string& code = "A010");
void product_maintenance(QWidget* owner, TradingStore& store, const std::string& number = "DENPAD001");
void invoice_viewer(QWidget* owner, const Document& document);
void order_book(
    QWidget* owner, TradingStore& store, const std::string& customer = "", const std::string& number = ""
);
void supplier_maintenance(QWidget* owner, TradingStore& store, const std::string& code = "");
std::optional<std::string> new_order(
    QWidget* owner, TradingStore& store, const std::string& part = "", const std::string& customer = ""
);

bool stock_adjustment(QWidget* owner, TradingStore& store, const std::string& number);
bool receive_payment(QWidget* owner, TradingStore& store, const Document& document);
std::optional<std::string> take_payment(QWidget* owner, TradingStore& store, const SaleDraft& draft);
}
