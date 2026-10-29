#include "documents/credit_note_window.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/combo.h"
#include "style/data_table.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/section.h"
#include "style/text_area.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <stdexcept>

namespace autopart::app {
CreditNoteWindow::CreditNoteWindow(TradingStore& store, const std::string& invoice_number)
    : Window(home, "Credit note", 1180, 810), store_(store) {
    setObjectName("creditNote");

    auto* layout = page_layout(body());
    page_description(layout, "Choose an invoice, select returned parts, then review the credit amount.");
    build_invoice(layout, invoice_number);
    build_lines(layout);
    build_selection(layout);
    build_summary(layout);
    build_actions(layout);

    if (!invoice_number.empty()) {
        load_invoice();
    }
}

void CreditNoteWindow::build_invoice(QVBoxLayout* layout, const std::string& invoice_number) {
    auto* invoice = section(body(), "Original invoice");
    layout->addWidget(invoice);

    invoice_number_ = input(invoice, to_qstring(invoice_number));
    uppercase(invoice_number_);
    on_enter(invoice_number_, [this] { load_invoice(); });
    customer_ = input(invoice, {}, true);

    auto* fields = new QHBoxLayout(invoice);
    fields->addWidget(form_field(invoice, "Invoice number", invoice_number_));
    fields->addWidget(
        shortcut_button(invoice, "Find invoice  F5", [this] { find_invoice(); }), 0, Qt::AlignBottom
    );
    fields->addWidget(button(invoice, "Load invoice", [this] { load_invoice(); }), 0, Qt::AlignBottom);
    fields->addWidget(form_field(invoice, "Customer", customer_), 2);
}

void CreditNoteWindow::build_lines(QVBoxLayout* layout) {
    lines_ = data_table(
        body(),
        {{"Line", 60},
         {"Part number", 150},
         {"Description", 250},
         {"Sold", 70, true},
         {"To credit", 100, true},
         {"Reason", 90},
         {"Unit (USD)", 110, true},
         {"Already credited", 140, true},
         {"Source invoice", 150}},
        "Load the original invoice above to choose parts for credit."
    );
    layout->addWidget(lines_, 1);
}

void CreditNoteWindow::build_selection(QVBoxLayout* layout) {
    auto* selection = section(body(), "Selected line");
    layout->addWidget(selection);

    quantity_ = input(selection, "1");
    quantity_->setMaximumWidth(100);

    QStringList reasons;
    for (const auto& reason : credit_reasons()) {
        reasons << to_qstring(reason.code + "  " + reason.description);
    }
    reason_ = combo(selection, reasons);

    auto* fields = new QHBoxLayout(selection);
    fields->addWidget(form_field(selection, "Return quantity", quantity_));
    fields->addWidget(form_field(selection, "Credit reason", reason_), 1);
    fields->addWidget(
        shortcut_button(selection, "Apply line  F4", [this] { apply_line(); }), 0, Qt::AlignBottom
    );
    fields->addWidget(
        shortcut_button(selection, "Remove  F3", [this] { remove_line(); }, "danger"), 0, Qt::AlignBottom
    );
}

void CreditNoteWindow::build_summary(QVBoxLayout* layout) {
    auto* page = body();
    auto* summary = new QHBoxLayout;
    layout->addLayout(summary);

    comments_ = text_area(page);
    comments_->setMaximumHeight(100);
    summary->addWidget(form_field(page, "Credit note comments", comments_), 2);

    auto* totals = section(page, "Credit totals (USD)");
    totals_ = label(totals, "No lines selected", "section-title");
    (new QVBoxLayout(totals))->addWidget(totals_);
    summary->addWidget(totals, 1);

    status_ = label(page, "Load an invoice to select returned parts.", "hint");
    layout->addWidget(status_);
    layout->addWidget(
        label(page, "Credits post to the customer's account. No money is automatically refunded.", "notice")
    );
}

void CreditNoteWindow::build_actions(QVBoxLayout* layout) {
    auto* page = body();
    auto* actions = action_bar(layout);

    post_button_ = shortcut_button(page, "Post credit note  F2", [this] { post_credit_note(); }, "primary");
    post_button_->setEnabled(false);

    actions->addWidget(button(page, "Close", [this] { reject(); }));
    actions->addStretch();
    actions->addWidget(post_button_);
}

void CreditNoteWindow::find_invoice() {
    if (const auto number = choose_document(this, store_)) {
        invoice_number_->setText(to_qstring(*number));
        load_invoice();
    }
}

void CreditNoteWindow::load_invoice() {
    const auto document = store_.document(trimmed_string(invoice_number_->text()));
    if (document.type != "INVOICE") {
        throw std::runtime_error("Select an invoice, not an existing credit note.");
    }

    invoice_ = document;
    selections_.clear();
    request_id_ = request_key();
    customer_->setText(to_qstring(document.customer.code + " - " + document.customer.name));
    refresh();
}

void CreditNoteWindow::apply_line() {
    if (!invoice_) {
        throw std::runtime_error("Load the original invoice first.");
    }

    const int row = selected_row(lines_);
    if (row < 0) {
        throw std::runtime_error("Select the invoice line to credit.");
    }

    const SaleLine& line = invoice_->lines.at(row);
    const int quantity = parse_quantity(trimmed_string(quantity_->text()));
    if (quantity > line.quantity - line.credited_quantity) {
        throw std::runtime_error("Return quantity exceeds the uncredited quantity.");
    }

    const CreditSelection selection{row + 1, quantity, credit_reasons().at(reason_->currentIndex()).code};
    const auto existing = std::ranges::find(selections_, selection.line, &CreditSelection::line);
    if (existing == selections_.end()) {
        selections_.push_back(selection);
    } else {
        *existing = selection;
    }
    refresh();
}

void CreditNoteWindow::remove_line() {
    const int line_number = selected_row(lines_) + 1;
    std::erase_if(selections_, [line_number](const CreditSelection& selection) {
        return selection.line == line_number;
    });
    refresh();
}

void CreditNoteWindow::post_credit_note() {
    if (!invoice_) {
        throw std::runtime_error("Load the original invoice first.");
    }

    const auto number = store_.post_credit(
        invoice_->number, selections_, trimmed_string(comments_->toPlainText()), request_id_
    );
    invoice_viewer(this, store_.document(number));
    inform(this, to_qstring("Credit Note " + number + " Generated."));
    accept();
}

void CreditNoteWindow::refresh() {
    if (!invoice_) {
        return;
    }

    show_lines();
    show_totals();

    status_->setText(
        selections_.empty()
            ? "No credit lines selected. Select a row, enter its return quantity, then Select / Update line."
            : QString("%1 credit line(s) selected. Post credit note completes the return.")
                  .arg(selections_.size())
    );
    post_button_->setEnabled(!selections_.empty());
}

void CreditNoteWindow::show_lines() {
    std::vector<QStringList> rows;

    for (const auto& line : invoice_->lines) {
        const int line_number = static_cast<int>(rows.size()) + 1;
        const CreditSelection selection = selection_for(line_number);

        rows.push_back(
            {QString::number(line_number),
             to_qstring(line.part),
             to_qstring(line.description),
             QString::number(line.quantity),
             QString::number(selection.quantity),
             to_qstring(selection.reason),
             to_qstring(money(line.unit_price)),
             QString::number(line.credited_quantity),
             to_qstring(invoice_->number)}
        );
    }

    const int previous_row = selected_row(lines_);
    set_rows(lines_, rows);
    select_row(lines_, std::max(previous_row, 0));
}

void CreditNoteWindow::show_totals() {
    Money goods = 0;
    Money tax = 0;

    for (const auto& selection : selections_) {
        const SaleLine credit = credit_line(invoice_->lines.at(selection.line - 1), selection);
        goods -= credit.net;
        tax -= credit.tax;
    }

    totals_->setText(to_qstring(
        "Goods    " + money(goods) + "\nTax        " + money(tax) + "\nTotal     " + money(goods + tax)
    ));
}

CreditSelection CreditNoteWindow::selection_for(int line_number) const {
    const auto selection = std::ranges::find(selections_, line_number, &CreditSelection::line);
    return selection == selections_.end() ? CreditSelection{} : *selection;
}

void credit_notes(QWidget*, TradingStore& store, const std::string& invoice) {
    (new CreditNoteWindow(store, invoice))->open_window();
}
}
