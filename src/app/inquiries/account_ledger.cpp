#include "inquiries/account_ledger.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/combo.h"
#include "style/csv_export.h"
#include "style/data_table.h"
#include "style/date_range.h"
#include "style/filter_bar.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/section.h"
#include "style/summary_bar.h"
#include "style/text_conversion.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <stdexcept>

namespace autopart::app {
namespace {
QStringList entry_row(const LedgerEntry& entry) {
    return {
        to_qstring(entry.reference),
        to_qstring(entry.order_reference),
        to_qstring(entry.type),
        to_qstring(entry.date),
        to_qstring(money(entry.amount)),
        to_qstring(money(entry.outstanding)),
        to_qstring(money(entry.balance)),
        to_qstring(entry.document)
    };
}

std::string csv_line(const LedgerEntry& entry) {
    return csv_text(entry.reference) + ',' + csv_text(entry.document) + ',' + csv_text(entry.type) + ',' +
           csv_text(entry.date) + ',' + money(entry.amount) + ',' + money(entry.outstanding) + ',' +
           money(entry.balance) + '\n';
}
}

AccountLedger::AccountLedger(TradingStore& store, const std::string& customer_code)
    : Window(home, "Account ledger", 1180, 790), store_(store), customer_code_(customer_code) {
    setObjectName("accountLedger");
    build();
}

void AccountLedger::build() {
    auto* layout = page_layout(reset_body());
    page_description(layout, "Review customer transactions, outstanding amounts and payments.");

    build_customer(layout);
    build_filters(layout);
    build_entries(layout);
    build_actions(layout);

    show_body();
    refresh();
    focus_field(account_);
}

void AccountLedger::build_customer(QVBoxLayout* layout) {
    const auto customer = store_.customer(customer_code_);
    auto* account = section(body(), "Customer account");
    auto* details = new QHBoxLayout(account);
    layout->addWidget(account);

    account_ = input(account, to_qstring(customer_code_));
    account_->setMaximumWidth(180);
    uppercase(account_);
    on_enter(account_, [this] { switch_account(); });
    details->addWidget(form_field(account, "Account code", account_));
    details->addWidget(
        shortcut_button(account, "Find customer  F4", [this] { find_customer(); }), 0, Qt::AlignBottom
    );

    const auto contact_details =
        customer.accounts_contact + "  " + customer.telephone + "\n" + customer.email;
    auto* contact = new QVBoxLayout;
    contact->addWidget(label(account, to_qstring(customer.name), "section-title"));
    contact->addWidget(label(account, to_qstring(contact_details), "hint"));
    details->addLayout(contact, 2);

    balance_ = summary_value(details, "Account balance (USD)", {}, true);
}

void AccountLedger::build_filters(QVBoxLayout* layout) {
    FilterBar filters(layout, "Filter transactions");

    dates_ = new DateRange(filters.section(), [this] { refresh(); });
    type_ = combo(filters.section(), {"All", "INV", "CSH", "CRN"});
    include_settled_ = new QCheckBox("Include settled", filters.section());
    include_settled_->setChecked(true);

    filters.add_field("From date", dates_->from());
    filters.add_field("To date", dates_->to());
    filters.add_field("Transaction type", type_);
    filters.add(include_settled_);
    filters.add_actions([this] { switch_account(); }, [this] { reset_filters(); });
}

void AccountLedger::build_entries(QVBoxLayout* layout) {
    entries_ = data_table(
        body(),
        {{"Reference", 150},
         {"Order reference", 140},
         {"Type", 70},
         {"Date", 115},
         {"Original (USD)", 130, true},
         {"Outstanding", 120, true},
         {"Running balance", 140, true},
         {"Document", 150}},
        "No transactions match. Reset the filters or complete a sale for this customer."
    );
    entries_->setObjectName("ledgerEntries");
    on_row_activated(entries_, [this] { open_document(); });
    connect(entries_, &QTableWidget::itemSelectionChanged, this, [this] { enable_actions(); });
    layout->addWidget(entries_, 1);

    count_ = label(body(), "", "hint");
    layout->addWidget(count_);
}

void AccountLedger::build_actions(QVBoxLayout* layout) {
    auto* page = body();
    auto* actions = action_bar(layout);

    actions->addWidget(button(page, "Close", [this] { reject(); }));
    actions->addWidget(shortcut_button(page, "Refresh  F7", [this] { refresh(); }));
    actions->addStretch();
    actions->addWidget(shortcut_button(page, "Export CSV  F6", [this] { export_entries(); }));

    receive_payment_ = shortcut_button(page, "Receive payment  F5", [this] { take_account_payment(); });
    actions->addWidget(receive_payment_);

    open_document_ = shortcut_button(page, "Open document  F2", [this] { open_document(); }, "primary");
    actions->addWidget(open_document_);
}

void AccountLedger::find_customer() {
    const auto chosen = choose_customer(this, store_);
    if (!chosen) {
        return;
    }
    customer_code_ = *chosen;
    build();
}

void AccountLedger::switch_account() {
    const auto chosen = resolve_customer(this, store_, trimmed_string(account_->text()));
    if (!chosen) {
        return;
    }
    if (*chosen == customer_code_) {
        refresh();
        return;
    }
    customer_code_ = *chosen;
    build();
}

void AccountLedger::reset_filters() {
    dates_->clear();
    type_->setCurrentIndex(0);
    include_settled_->setChecked(true);
    refresh();
}

bool AccountLedger::passes_filters(const LedgerEntry& entry) const {
    const bool is_any_type = type_->currentIndex() == 0;
    return dates_->includes(entry.date) && (is_any_type || to_qstring(entry.type) == type_->currentText()) &&
           (include_settled_->isChecked() || entry.outstanding != 0);
}

void AccountLedger::refresh() {
    dates_->require_valid();

    visible_entries_.clear();
    std::vector<QStringList> rows;
    for (const auto& entry : store_.ledger(customer_code_)) {
        if (!passes_filters(entry)) {
            continue;
        }
        visible_entries_.push_back(entry);
        rows.push_back(entry_row(entry));
    }

    set_rows(entries_, rows);
    select_row(entries_, 0);
    enable_actions();

    balance_->setText(to_qstring(money(store_.account_balance(customer_code_))));
    count_->setText(QString(
                        "%1 transactions  |  All amounts in USD. Running balances include transactions "
                        "outside the filters."
    )
                        .arg(rows.size()));
}

void AccountLedger::enable_actions() {
    const int row = selected_row(entries_);
    open_document_->setEnabled(row >= 0);
    receive_payment_->setEnabled(row >= 0 && visible_entries_.at(row).outstanding > 0);
}

void AccountLedger::open_document() {
    const int row = selected_row(entries_);
    if (row >= 0) {
        invoice_inquiry(this, store_, visible_entries_.at(row).document);
    }
}

void AccountLedger::take_account_payment() {
    const int row = selected_row(entries_);
    if (row < 0) {
        throw std::runtime_error("Select an account transaction.");
    }

    const auto document = store_.document(visible_entries_.at(row).document);
    if (document.outstanding <= 0) {
        throw std::runtime_error("The selected document has no outstanding payment.");
    }
    if (receive_payment(this, store_, document)) {
        refresh();
    }
}

void AccountLedger::export_entries() {
    std::string contents = "Reference,Document,Type,Date,Original Value,Outstanding,Running Balance\n";
    for (const auto& entry : visible_entries_) {
        contents += csv_line(entry);
    }

    const auto file_name = to_qstring(customer_code_ + "-ledger.csv");
    if (export_csv(this, {"Export account transactions", file_name, "ledger", contents})) {
        inform(this, "Account transactions exported.");
    }
}

void account_ledger(QWidget* owner, TradingStore& store, const std::string& customer) {
    const auto first_customer = store.customers("", 1);
    if (first_customer.empty()) {
        inform(owner, "No customer accounts yet. Create one in Customer maintenance.");
        return;
    }

    auto code = customer;
    try {
        store.customer(code);
    } catch (const std::exception&) {
        code = first_customer.front().code;
    }
    (new AccountLedger(store, code))->open_window();
}
}
