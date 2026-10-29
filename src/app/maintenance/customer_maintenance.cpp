#include "maintenance/customer_maintenance.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/combo.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/record_form.h"
#include "style/section.h"
#include "style/text_area.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

#include <algorithm>

namespace autopart::app {
CustomerMaintenance::CustomerMaintenance(TradingStore& store, const std::string& code)
    : Window(home, "Customer maintenance", 950, 820), store_(store) {
    setObjectName("customerMaintenance");
    show_customer(code);
}

void CustomerMaintenance::show_customer(const std::string& code) {
    const auto customer = saved_customer(code);
    auto* layout = page_layout(reset_body());
    page_description(layout, "Contact details, delivery address and account terms.");

    build_details(layout, customer);
    build_account(layout, customer);
    record_actions(
        layout, this, "customer", {[this] { find(); }, [this] { show_customer({}); }, [this] { save(); }}
    );

    show_body();
    focus_field(fields_.front());
}

void CustomerMaintenance::build_details(QVBoxLayout* layout, const Customer& customer) {
    auto* details = section(layout->parentWidget(), "Customer details");
    auto* grid = new QGridLayout(details);
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(12);

    fields_ = record_fields(
        grid,
        {{"Account code", customer.code},
         {"Customer name", customer.name},
         {"Address", customer.address},
         {"City", customer.city},
         {"Postcode", customer.postcode},
         {"State / region", customer.state},
         {"Sales contact", customer.sales_contact},
         {"Telephone", customer.telephone},
         {"Accounts contact", customer.accounts_contact},
         {"Email", customer.email}}
    );
    layout->addWidget(details);
}

void CustomerMaintenance::build_account(QVBoxLayout* layout, const Customer& customer) {
    auto* account = section(layout->parentWidget(), "Account terms and notes");
    auto* grid = new QGridLayout(account);

    account_type_ = combo(account, {"CASH", "ACCOUNT"}, customer.account_type == "ACCOUNT" ? 1 : 0);
    credit_limit_ = input(account, to_qstring(money(customer.credit_limit)));
    credit_limit_->setAlignment(Qt::AlignRight);
    home_branch_ = branch_choice(account, customer.branch.empty() ? store_.branch().code : customer.branch);
    notes_ = text_area(account, to_qstring(customer.notes));

    grid->addWidget(form_field(account, "Account type", account_type_), 0, 0);
    grid->addWidget(form_field(account, "Credit limit (USD)", credit_limit_), 0, 1);
    grid->addWidget(form_field(account, "Home branch", home_branch_), 0, 2);
    grid->addWidget(form_field(account, "Customer notes", notes_), 1, 0, 1, 3);
    layout->addWidget(account, 1);
}

QComboBox* CustomerMaintenance::branch_choice(QWidget* parent, const std::string& selected_code) {
    auto* choice = combo(parent, {});
    choice->setObjectName("homeBranch");

    for (const auto& branch : store_.branches()) {
        choice->addItem(to_qstring(branch.code + "  " + branch.name), to_qstring(branch.code));
    }
    choice->setCurrentIndex(std::max(0, choice->findData(to_qstring(selected_code))));
    return choice;
}

Customer CustomerMaintenance::saved_customer(const std::string& code) {
    try {
        return store_.customer(code);
    } catch (const std::exception&) {
        return {};
    }
}

std::string CustomerMaintenance::entered(int field_index) const {
    return trimmed_string(fields_.at(field_index)->text());
}

void CustomerMaintenance::save() {
    store_.save_customer({
        .code = entered(0),
        .name = entered(1),
        .address = entered(2),
        .city = entered(3),
        .postcode = entered(4),
        .state = entered(5),
        .sales_contact = entered(6),
        .telephone = entered(7),
        .accounts_contact = entered(8),
        .email = entered(9),
        .account_type = trimmed_string(account_type_->currentText()),
        .credit_limit = parse_money(trimmed_string(credit_limit_->text())),
        .notes = trimmed_string(notes_->toPlainText()),
        .branch = trimmed_string(home_branch_->currentData().toString()),
    });
    inform(this, "Customer saved.");
}

void CustomerMaintenance::find() {
    if (const auto code = choose_customer(this, store_)) {
        show_customer(*code);
    }
}

void customer_maintenance(QWidget*, TradingStore& store, const std::string& code) {
    (new CustomerMaintenance(store, code))->open_window();
}
}
