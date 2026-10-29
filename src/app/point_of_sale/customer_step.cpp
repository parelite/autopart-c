#include "point_of_sale/customer_step.h"
#include "point_of_sale/form_row.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/section.h"
#include "style/text_area.h"
#include "style/text_conversion.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

#include <stdexcept>
#include <utility>

namespace autopart::app {
CustomerStep::CustomerStep(
    QWidget* parent,
    TradingStore& store,
    SaleDraft& draft,
    const std::string& last_invoice,
    std::function<void()> customer_changed
)
    : SaleStep(parent),
      store_(store),
      draft_(draft),
      customer_changed_(std::move(customer_changed)),
      order_fields_(draft) {
    const Customer customer = draft_.customer.empty() ? Customer{} : store_.customer(draft_.customer);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(12);
    content()->addLayout(columns);

    build_sale(columns, customer);
    build_account(columns, customer, last_invoice);
    build_notes(customer);
}

void CustomerStep::build_sale(QHBoxLayout* columns, const Customer& customer) {
    auto* sale = section(this, "Customer and delivery");
    columns->addWidget(sale, 1);

    auto* form = new QFormLayout(sale);
    form->setVerticalSpacing(8);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    operator_ = input(sale, to_qstring(draft_.operator_code));
    operator_->setObjectName("operatorCode");
    uppercase(operator_);
    on_enter(operator_, [this] { enter_operator(); });
    form_row(form, "&Operator", operator_);

    customer_ = input(sale, to_qstring(draft_.customer));
    customer_->setObjectName("customerCode");
    uppercase(customer_);
    on_enter(customer_, [this] { enter_customer(); });
    form_row(form, "&Customer", customer_);

    order_fields_.add_order_and_delivery(form);
    enter_moves_on(order_fields_.order_number());

    auto* address =
        text_area(sale, to_qstring(customer.name + "\n" + customer.address + "\n" + customer.city), true);
    address->setMaximumHeight(96);
    form_row(form, "Delivery address", address);
    form_row(form, "Postcode / state", label(sale, to_qstring(customer.postcode + "  " + customer.state)));
}

void CustomerStep::build_account(
    QHBoxLayout* columns, const Customer& customer, const std::string& last_invoice
) {
    auto* account = section(this, "Account");
    columns->addWidget(account, 1);

    auto* form = new QFormLayout(account);
    form->setVerticalSpacing(8);

    const QString name = customer.name.empty() ? "Select a customer with F5" : to_qstring(customer.name);
    form_row(form, "Customer name", label(account, name, "field-label"));

    const std::vector<std::pair<QString, QString>> captioned_details{
        {"Account type", to_qstring(customer.account_type)},
        {"Document type", "INVOICE"},
        {"Credit limit (USD)", to_qstring(money(customer.credit_limit))},
        {"Sales contact", to_qstring(customer.sales_contact)},
        {"Telephone", to_qstring(customer.telephone)},
        {"Accounts contact", to_qstring(customer.accounts_contact)},
        {"Email", to_qstring(customer.email)}
    };
    for (const auto& [caption, text] : captioned_details) {
        auto* detail = label(account, text);
        // Without this a long email address widens the whole page.
        detail->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        form_row(form, caption, detail);
    }

    if (!last_invoice.empty()) {
        form_row(form, "Last invoice", label(account, to_qstring(last_invoice)));
    }
}

void CustomerStep::build_notes(const Customer& customer) {
    auto* columns = new QHBoxLayout;
    columns->setSpacing(12);
    content()->addLayout(columns, 1);

    auto* customer_notes = section(this, "Customer notes");
    columns->addWidget(customer_notes, 1);

    auto* notes = text_area(customer_notes, to_qstring(customer.notes), true);
    if (!customer.notes.empty()) {
        notes->setProperty("role", "part-note");
    }
    auto* notes_layout = new QVBoxLayout(customer_notes);
    notes_layout->addWidget(notes);

    auto* sales_information = section(this, "Sales information");
    columns->addWidget(sales_information, 1);

    auto* comments = order_fields_.add_comments(sales_information);
    comments->setPlaceholderText("Notes to print on the invoice");
    auto* comments_layout = new QVBoxLayout(sales_information);
    comments_layout->addWidget(comments);
}

void CustomerStep::capture() {
    const auto typed_operator = trimmed_string(operator_->text());
    if (typed_operator != draft_.operator_code) {
        const auto code = resolve_operator(window(), store_, typed_operator);
        if (!code) {
            throw std::runtime_error("Choose an operator before continuing.");
        }
        draft_.operator_code = *code;
    }

    const auto typed_customer = trimmed_string(customer_->text());
    if (draft_.customer.empty() || typed_customer != draft_.customer) {
        const auto code = resolve_customer(window(), store_, typed_customer);
        if (!code) {
            throw std::runtime_error("Choose a customer before continuing.");
        }
        draft_.customer = *code;
    }

    order_fields_.capture();
}

void CustomerStep::focus_entry() {
    for (auto* field : {operator_, customer_}) {
        if (field->text().isEmpty()) {
            focus_field(field);
            return;
        }
    }
    focus_field(order_fields_.order_number());
}

void CustomerStep::search() {
    if (operator_->hasFocus()) {
        if (const auto code = choose_operator(window(), store_, trimmed_string(operator_->text()))) {
            set_operator(*code);
        }
        return;
    }

    if (const auto code = choose_customer(window(), store_)) {
        customer_->setText(to_qstring(*code));
        enter_customer();
    }
}

void CustomerStep::show_operator() {
    operator_->setText(to_qstring(draft_.operator_code));
}

void CustomerStep::enter_operator() {
    if (const auto code = resolve_operator(window(), store_, trimmed_string(operator_->text()))) {
        set_operator(*code);
        focus_field(customer_);
    }
}

void CustomerStep::enter_customer() {
    capture();
    customer_changed_();
}

void CustomerStep::set_operator(const std::string& code) {
    draft_.operator_code = code;
    show_operator();
}
}
