#include "point_of_sale/payment_dialog.h"
#include "point_of_sale/card_dialog.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/data_table.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/section.h"
#include "style/summary_bar.h"
#include "style/text_conversion.h"

#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <stdexcept>

namespace autopart::app {
PaymentDialog::PaymentDialog(QWidget* owner, TradingStore& store, const SaleDraft& draft)
    : Window(owner, "Take payment", 850, 700),
      store_(store),
      draft_(draft),
      remaining_(total_lines(draft.lines).total) {
    setObjectName("takePayment");
    const auto customer = store_.customer(draft_.customer);

    auto* layout = page_layout(body());
    page_description(
        layout, to_qstring(customer.name + "  |  " + std::to_string(draft_.lines.size()) + " sale lines")
    );
    build_amounts(layout);
    build_methods(layout);
    build_applied_payments(layout);
    build_actions(layout, customer.account_type == "ACCOUNT");

    focus_field(amount_);
}

void PaymentDialog::build_amounts(QVBoxLayout* layout) {
    const QString total = to_qstring(money(remaining_));

    auto* summary = summary_bar(layout);
    summary_value(summary, "Sale total (USD)", total);
    balance_ = summary_value(summary, "Remaining (USD)", total, true);
    balance_->setObjectName("paymentBalance");

    amount_ = input(body(), total);
    amount_->setObjectName("paymentAmount");
    amount_->setAlignment(Qt::AlignRight);
    layout->addWidget(form_field(body(), "Amount tendered (USD)", amount_));
}

void PaymentDialog::build_methods(QVBoxLayout* layout) {
    auto* methods = section(body(), "Record a payment");
    layout->addWidget(methods);

    auto* choices = new QGridLayout(methods);
    choices->addWidget(shortcut_button(methods, "Cash  F2", [this] { take(Method::cash); }, "primary"), 0, 0);
    choices->addWidget(shortcut_button(methods, "Cheque  F3", [this] { take(Method::cheque); }), 0, 1);
    choices->addWidget(shortcut_button(methods, "Card simulator  F4", [this] { take(Method::card); }), 1, 0);
    choices->addWidget(
        shortcut_button(methods, "Klipboard simulator  F5", [this] { take(Method::card); }), 1, 1
    );

    layout->addWidget(label(
        body(),
        "Choose a method to apply the amount above. The invoice is posted when the remaining balance is "
        "paid.",
        "hint"
    ));
}

void PaymentDialog::build_applied_payments(QVBoxLayout* layout) {
    applied_payments_ = data_table(
        body(),
        {{"Payment method", 420}, {"Applied (USD)", 170, true}},
        "No payments applied yet. You can split the amount between payment methods."
    );
    layout->addWidget(applied_payments_, 1);
    layout->addWidget(
        label(body(), "Card and pay-by-link options are simulations. No money is collected.", "notice")
    );
}

void PaymentDialog::build_actions(QVBoxLayout* layout, bool can_post_on_account) {
    auto* actions = action_bar(layout);
    actions->addWidget(button(body(), "Back to sale", [this] { reject(); }));
    actions->addStretch();

    if (can_post_on_account) {
        actions->addWidget(button(body(), "Post remaining on account", [this] {
            post(tenders_);
            accept();
        }));
    }
}

void PaymentDialog::take(Method method) {
    const Money amount = parse_money(trimmed_string(amount_->text()));
    if (amount <= 0) {
        throw std::runtime_error("Enter a payment amount greater than zero.");
    }
    if (method != Method::cash && amount > remaining_) {
        throw std::runtime_error("Non-cash payment cannot exceed the balance.");
    }

    const auto tender = confirm_tender(method, amount);
    if (!tender) {
        return;
    }

    if (tender->amount < remaining_) {
        tenders_.push_back(*tender);
        remaining_ -= tender->amount;
        show_remaining();
        return;
    }

    auto settled_tenders = tenders_;
    settled_tenders.push_back(*tender);
    post(settled_tenders);

    if (amount > remaining_) {
        inform(this, to_qstring("Change due: " + money(amount - remaining_) + " USD"));
    }
    accept();
}

std::optional<Tender> PaymentDialog::confirm_tender(Method method, Money amount) {
    const Money applied = std::min(amount, remaining_);
    if (method != Method::card) {
        return Tender{method == Method::cash ? "Cash" : "Cheque", applied, ""};
    }

    CardDialog card(this, amount);
    if (card.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    return Tender{card.method(), applied, "SIMULATED - no funds moved"};
}

void PaymentDialog::show_remaining() {
    const QString remaining = to_qstring(money(remaining_));
    balance_->setText(remaining);
    amount_->setText(remaining);

    std::vector<QStringList> rows;
    for (const auto& tender : tenders_) {
        rows.push_back({to_qstring(tender.method), to_qstring(money(tender.amount))});
    }
    set_rows(applied_payments_, rows);
    focus_field(amount_);
}

void PaymentDialog::post(const std::vector<Tender>& tenders) {
    document_number_ = store_.post_sale(draft_, tenders);
}

std::optional<std::string> take_payment(QWidget* owner, TradingStore& store, const SaleDraft& draft) {
    if (total_lines(draft.lines).total == 0) {
        return store.post_sale(draft, {});
    }

    PaymentDialog dialog(owner, store, draft);
    dialog.exec();
    return dialog.document_number();
}
}
