#include "documents/invoice_inquiry.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/data_table.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/page_layout.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <stdexcept>

namespace autopart::app {
namespace {
std::optional<std::string> latest_document(TradingStore& store) {
    const auto documents = store.documents("", "", 1);
    if (documents.empty()) {
        return std::nullopt;
    }
    return documents.front().number;
}

QString payment_status(Money outstanding) {
    if (outstanding > 0) {
        return "Payment outstanding";
    }
    return outstanding < 0 ? "Credit on account" : "Paid";
}

QStringList line_row(const SaleLine& line) {
    return {
        to_qstring(line.part),
        to_qstring(line.description),
        QString::number(line.quantity),
        to_qstring(money(line.unit_price)),
        to_qstring(percentage(line.discount_basis_points)),
        to_qstring(money(line.net)),
        to_qstring(percentage(line.tax_basis_points)),
        QString::number(line.credited_quantity),
        to_qstring(line.reason)
    };
}
}

InvoiceInquiry::InvoiceInquiry(TradingStore& store, const std::string& number)
    : Window(home, "Invoice inquiry", 1180, 810), store_(store) {
    setObjectName("invoiceInquiry");
    load(number);
}

void InvoiceInquiry::load(const std::string& number) {
    if (number.empty()) {
        document_.reset();
    } else {
        document_ = store_.document(number);
    }
    build();
}

void InvoiceInquiry::build() {
    auto* layout = page_layout(reset_body());
    page_description(
        layout, "View a posted invoice or credit note, receive payment, and open the printable document."
    );

    build_lookup(layout);
    if (document_) {
        build_header(layout);
    }
    build_lines(layout);
    if (document_) {
        auto* summary = new QHBoxLayout;
        layout->addLayout(summary);
        build_notes(summary);
        build_totals(summary);
    }
    build_actions(layout);

    show_body();
    focus_field(number_);
}

void InvoiceInquiry::build_lookup(QVBoxLayout* layout) {
    auto* page = body();
    auto* lookup = new QHBoxLayout;
    layout->addLayout(lookup);

    number_ = input(page, document_ ? to_qstring(document_->number) : QString{});
    number_->setObjectName("invoiceNumber");
    number_->setMaximumWidth(240);
    uppercase(number_);
    on_enter(number_, [this] { load(trimmed_string(number_->text())); });

    lookup->addWidget(form_field(page, "Document number", number_));
    lookup->addWidget(
        shortcut_button(page, "Find document  F5", [this] { find_document(); }), 0, Qt::AlignBottom
    );
    lookup->addStretch();
    lookup->addWidget(shortcut_button(page, "Previous  F11", [this] { step(older); }), 0, Qt::AlignBottom);
    lookup->addWidget(shortcut_button(page, "Next  F12", [this] { step(newer); }), 0, Qt::AlignBottom);
}

void InvoiceInquiry::build_header(QVBoxLayout* layout) {
    const Customer& customer = document_->customer;
    const std::string address =
        customer.code + "  |  " + customer.address + "  " + customer.city + "  " + customer.postcode;
    const std::string issued = "Issued " + document_->date + "  " + document_->time + "  |  Operator " +
                               document_->operator_code + "  |  Branch " + document_->branch;
    const std::string order =
        "Order: " + (document_->order_reference.empty() ? "Not supplied" : document_->order_reference);

    auto* header = section(body(), to_qstring(document_->type + "  " + document_->number));
    layout->addWidget(header);

    auto* grid = new QGridLayout(header);
    grid->addWidget(label(header, to_qstring(customer.name), "section-title"), 0, 0);
    grid->addWidget(label(header, payment_status(document_->outstanding), "status"), 0, 1, Qt::AlignRight);
    grid->addWidget(label(header, to_qstring(address)), 1, 0, 1, 2);
    grid->addWidget(label(header, to_qstring(issued), "hint"), 2, 0);
    grid->addWidget(label(header, to_qstring(order), "hint"), 2, 1);
}

void InvoiceInquiry::build_lines(QVBoxLayout* layout) {
    auto* lines = data_table(
        body(),
        {{"Part number", 150},
         {"Description", 260},
         {"Qty", 65, true},
         {"Unit (USD)", 110, true},
         {"Disc %", 80, true},
         {"Net (USD)", 110, true},
         {"Tax %", 80, true},
         {"Credited qty", 110, true},
         {"Reason", 140}},
        "No document selected. Use Find document (F5), or complete a sale to create an invoice."
    );
    layout->addWidget(lines, 1);

    if (!document_) {
        return;
    }

    std::vector<QStringList> rows;
    for (const auto& line : document_->lines) {
        rows.push_back(line_row(line));
    }
    set_rows(lines, rows);
}

void InvoiceInquiry::build_notes(QHBoxLayout* layout) {
    const std::string comments = document_->comments.empty() ? "No invoice notes." : document_->comments;

    auto* notes = section(body(), "Delivery and notes");
    layout->addWidget(notes, 1);

    auto* content = new QVBoxLayout(notes);
    content->addWidget(label(notes, to_qstring(document_->delivery)));
    content->addWidget(label(notes, to_qstring(comments), "hint"));
    if (!document_->source_invoice.empty()) {
        content->addWidget(label(notes, to_qstring("Credit against " + document_->source_invoice)));
    }
}

void InvoiceInquiry::build_totals(QHBoxLayout* layout) {
    auto* totals = section(body(), "Invoice totals (USD)");
    auto* grid = new QGridLayout(totals);
    layout->addWidget(totals, 1);

    const auto add_total = [totals, grid](const QString& caption, Money amount, const char* role = nullptr) {
        const int row = grid->count() / 2;
        grid->addWidget(label(totals, caption, "hint"), row, 0);

        auto* figure = label(totals, to_qstring(money(amount)), role);
        figure->setAlignment(Qt::AlignRight);
        grid->addWidget(figure, row, 1);
    };
    add_total("Goods", document_->totals.goods);
    add_total("Tax", document_->totals.tax);
    add_total("Total", document_->totals.total, "value");
    add_total("Outstanding", document_->outstanding);
}

void InvoiceInquiry::build_actions(QVBoxLayout* layout) {
    auto* page = body();
    auto* ledger = button(page, "Account ledger", [this] { open_ledger(); });
    auto* credit = button(page, "Create credit note", [this] { create_credit_note(); });
    auto* payment = shortcut_button(page, "Receive payment  F7", [this] { take_payment(); });
    auto* print = shortcut_button(page, "View / print  F2", [this] { open_printable(); }, "primary");

    ledger->setEnabled(document_.has_value());
    credit->setEnabled(document_ && document_->type == "INVOICE");
    payment->setEnabled(document_ && document_->outstanding > 0);
    print->setEnabled(document_.has_value());

    auto* actions = action_bar(layout);
    actions->addWidget(button(page, "Close", [this] { reject(); }));
    actions->addStretch();
    actions->addWidget(ledger);
    actions->addWidget(credit);
    actions->addWidget(payment);
    actions->addWidget(print);
}

void InvoiceInquiry::step(Direction direction) {
    const auto number =
        document_ ? store_.adjacent_document(document_->number, direction) : latest_document(store_);
    if (number) {
        load(*number);
    }
}

void InvoiceInquiry::find_document() {
    if (const auto number = choose_document(this, store_)) {
        load(*number);
    }
}

void InvoiceInquiry::open_ledger() {
    account_ledger(this, store_, document_->customer.code);
}

void InvoiceInquiry::create_credit_note() {
    credit_notes(this, store_, document_->number);
}

void InvoiceInquiry::take_payment() {
    if (!document_) {
        return;
    }
    if (document_->outstanding <= 0) {
        throw std::runtime_error("This document has no outstanding payment to collect.");
    }
    if (receive_payment(this, store_, *document_)) {
        load(document_->number);
    }
}

void InvoiceInquiry::open_printable() {
    if (document_) {
        invoice_viewer(this, *document_);
    }
}

void invoice_inquiry(QWidget*, TradingStore& store, const std::string& number) {
    const std::string shown_number = number.empty() ? latest_document(store).value_or("") : number;
    (new InvoiceInquiry(store, shown_number))->open_window();
}
}
