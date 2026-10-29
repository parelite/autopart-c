#include "orders/order_entry.h"
#include "orders/order_parts.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/combo.h"
#include "style/form_field.h"
#include "style/guarded.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <stdexcept>

namespace autopart::app {
OrderEntry::OrderEntry(
    QWidget* owner, TradingStore& store, const std::string& part, const std::string& customer
)
    : Window(owner, "New order", 1040, 760), store_(store) {
    setObjectName("orderEntry");

    auto* page = body();
    auto* layout = page_layout(page);
    page_description(
        layout,
        to_qstring(
            "Order stock into " + store_.branch().code + " " + store_.branch().name +
            ". The order number is issued when the order is placed."
        )
    );
    build_header(layout, customer);

    parts_ = new OrderParts(page, store_, part, [this] { summary_->setText(parts_->summary()); });
    layout->addWidget(parts_->section(), 1);

    comments_ = input(page);
    comments_->setObjectName("orderComments");
    comments_->setMaxLength(400);
    layout->addWidget(form_field(page, "Comments", comments_));

    build_actions(layout);
    connect_header();
    show_source();
    focus_field(supplier_);
}

void OrderEntry::build_header(QVBoxLayout* layout, const std::string& customer) {
    auto* header = section(layout->parentWidget(), "Order from");
    auto* grid = new QGridLayout(header);
    grid->setHorizontalSpacing(10);

    build_source_controls(header);
    build_detail_controls(header, customer);
    find_supplier_ = button(header, "Find  F5", [this] { find_supplier(); });

    place_header_fields(grid);
    layout->addWidget(header);
}

void OrderEntry::build_source_controls(QWidget* header) {
    kind_ = combo(header, {"Supplier", "Branch"});
    kind_->setObjectName("orderKind");

    supplier_ = input(header);
    supplier_->setObjectName("orderSupplier");
    supplier_->setPlaceholderText("Supplier code");
    uppercase(supplier_);
    supplier_name_ = label(header, "", "hint");

    branch_ = combo(header, {});
    branch_->setObjectName("orderBranch");
    for (const auto& branch : store_.branches()) {
        if (branch.code != store_.branch().code) {
            branch_->addItem(to_qstring(branch.code + "  " + branch.name), to_qstring(branch.code));
        }
    }
    kind_->setEnabled(branch_->count() > 0);
}

void OrderEntry::build_detail_controls(QWidget* header, const std::string& customer) {
    reference_ = input(header);
    reference_->setObjectName("orderReference");
    reference_->setMaxLength(40);

    due_ = date_input(header);
    due_->setObjectName("orderDue");

    customer_ = input(header, to_qstring(customer));
    customer_->setObjectName("orderCustomer");
    customer_->setPlaceholderText("Optional");
    uppercase(customer_);
}

void OrderEntry::place_header_fields(QGridLayout* grid) {
    auto* header = grid->parentWidget();
    supplier_field_ = form_field(header, "Supplier", supplier_);
    branch_field_ = form_field(header, "Branch", branch_);

    grid->addWidget(form_field(header, "Order from", kind_), 0, 0);
    grid->addWidget(supplier_field_, 0, 1);
    grid->addWidget(find_supplier_, 0, 2, Qt::AlignBottom);
    grid->addWidget(branch_field_, 0, 1, 1, 2);
    grid->addWidget(form_field(header, "Their reference", reference_), 0, 3);
    grid->addWidget(form_field(header, "Due date", due_), 0, 4);
    grid->addWidget(form_field(header, "For customer", customer_), 0, 5);
    grid->addWidget(supplier_name_, 1, 1, 1, 2);

    grid->setColumnStretch(1, 2);
    grid->setColumnStretch(3, 2);
    grid->setColumnStretch(5, 1);
}

void OrderEntry::build_actions(QVBoxLayout* layout) {
    auto* page = layout->parentWidget();
    auto* actions = action_bar(layout);

    summary_ = label(page, "", "hint");
    actions->addWidget(summary_, 1);
    actions->addWidget(button(page, "Cancel", [this] { reject(); }));
    actions->addWidget(shortcut_button(page, "Place order  F2", [this] { place(); }, "primary"));
}

void OrderEntry::connect_header() {
    on_key(this, Qt::Key_F5, [this] { find(); });
    connect(kind_, &QComboBox::currentIndexChanged, this, guarded(this, [this] { show_source(); }));
    connect(branch_, &QComboBox::currentIndexChanged, this, guarded(this, [this] { show_source(); }));
    connect(supplier_, &QLineEdit::textChanged, this, guarded(this, [this] { show_supplier(); }));
    on_enter(supplier_, [this] {
        use_supplier(resolve_supplier(this, store_, trimmed_string(supplier_->text())));
    });

    for (auto* field : {reference_, due_, customer_}) {
        enter_moves_on(field);
    }
}

bool OrderEntry::is_from_supplier() const {
    return kind_->currentIndex() == 0;
}

std::string OrderEntry::source_code() const {
    return trimmed_string(is_from_supplier() ? supplier_->text() : branch_->currentData().toString());
}

void OrderEntry::show_source() {
    const bool is_supplier = is_from_supplier();
    supplier_field_->setVisible(is_supplier);
    find_supplier_->setVisible(is_supplier);
    supplier_name_->setVisible(is_supplier);
    branch_field_->setVisible(!is_supplier);

    if (is_supplier) {
        parts_->supply_from_supplier();
    } else {
        parts_->supply_from_branch(source_code());
    }
}

void OrderEntry::show_supplier() {
    const auto code = trimmed_string(supplier_->text());
    if (code.empty()) {
        supplier_name_->clear();
        return;
    }

    try {
        const auto supplier = store_.supplier(code);
        const auto telephone = supplier.telephone.empty() ? "" : "  ·  " + supplier.telephone;
        const auto account =
            supplier.account_reference.empty() ? "" : "  ·  our account " + supplier.account_reference;
        supplier_name_->setText(to_qstring(supplier.name + telephone + account));
    } catch (const std::exception&) {
        supplier_name_->setText("Not a supplier code. Press Enter or F5 to search.");
    }
}

void OrderEntry::find() {
    if (is_from_supplier()) {
        find_supplier();
    } else {
        parts_->find_part();
    }
}

void OrderEntry::find_supplier() {
    use_supplier(choose_supplier(this, store_, trimmed_string(supplier_->text())));
}

void OrderEntry::use_supplier(const std::optional<std::string>& code) {
    if (!code) {
        return;
    }
    supplier_->setText(to_qstring(*code));
    parts_->focus_part();
}

Order OrderEntry::entered_order() const {
    Order order;
    order.kind = is_from_supplier() ? "SUPPLIER" : "BRANCH";
    order.source = source_code();
    if (order.source.empty()) {
        throw std::runtime_error(
            is_from_supplier() ? "Enter the supplier to order from." : "Choose the branch to order from."
        );
    }

    order.reference = trimmed_string(reference_->text());
    order.customer = trimmed_string(customer_->text());
    order.operator_code = operator_code.empty() ? "ADM" : operator_code;
    order.due_date = trimmed_string(due_->text());
    order.comments = trimmed_string(comments_->text());
    order.lines = parts_->lines();
    order.request_id = request_id_;
    return order;
}

void OrderEntry::place() {
    parts_->add_typed_part();
    placed_number_ = store_.place_order(entered_order());

    inform(
        this,
        to_qstring(
            "Order " + placed_number_ + " placed with " + store_.order(placed_number_).source_name +
            ".\nThe parts are now on order at " + store_.branch().code + "."
        )
    );
    accept();
}

std::optional<std::string>
new_order(QWidget* owner, TradingStore& store, const std::string& part, const std::string& customer) {
    OrderEntry entry(owner, store, part, customer);
    if (entry.exec() != QDialog::Accepted) {
        return {};
    }
    return entry.placed_number();
}
}
