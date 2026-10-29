#include "orders/order_book.h"
#include "orders/receive_order.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/combo.h"
#include "style/data_table.h"
#include "style/form_field.h"
#include "style/guarded.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/search_input.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace autopart::app {
namespace {
constexpr int order_limit = 500;

QString status_caption(const std::string& status) {
    if (status == "OPEN") {
        return "Open";
    }
    if (status == "PART") {
        return "Part received";
    }
    return status == "RECEIVED" ? "Received" : "Cancelled";
}
}

OrderBook::OrderBook(TradingStore& store, const std::string& customer, const std::string& number)
    : Window(home, "Orders", 1180, 800), store_(store), customer_(customer) {
    setObjectName("orderBook");

    auto* layout = page_layout(body());
    page_description(
        layout,
        to_qstring(
            "Stock ordered into " + store_.branch().code + " " + store_.branch().name +
            " from suppliers and other branches."
        )
    );
    build_filters(layout);
    build_orders(layout);
    build_lines(layout);
    build_actions(layout);
    connect_filters();

    if (!number.empty()) {
        show_order(number);
    }
    refresh();
    focus_field(search_);
}

void OrderBook::build_filters(QVBoxLayout* layout) {
    auto* page = layout->parentWidget();
    search_ =
        new SearchInput(page, "Order number, supplier, reference, customer or part", [this] { refresh(); });
    search_->setObjectName("orderSearch");
    view_ = combo(page, {"Open orders", "All orders", to_qstring("Requested from " + store_.branch().code)});
    view_->setObjectName("orderView");
    customer_note_ = label(page, "", "status-pill");
    clear_customer_ = button(page, "All customers", [this] { show_all_customers(); });

    auto* filters = new QHBoxLayout;
    filters->addWidget(form_field(page, "Search", search_), 3);
    filters->addWidget(form_field(page, "Show", view_), 1);
    filters->addWidget(customer_note_, 0, Qt::AlignBottom);
    filters->addWidget(clear_customer_, 0, Qt::AlignBottom);
    layout->addLayout(filters);
}

void OrderBook::build_orders(QVBoxLayout* layout) {
    list_ = data_table(
        layout->parentWidget(),
        {{"Order", 110},
         {"Type", 70},
         {"From", 200},
         {"Their ref", 100},
         {"Customer", 80},
         {"Ordered", 90},
         {"Due", 90},
         {"Lines", 50, true},
         {"Units due", 75, true},
         {"Value", 85, true},
         {"Status", 100}},
        "No orders to show. Press F2 to order from a supplier or another branch."
    );
    list_->setObjectName("orders");
    stretch_column(list_, 2);
    layout->addWidget(list_, 3);

    connect(list_, &QTableWidget::itemSelectionChanged, this, guarded(this, [this] {
                show_selected_order();
            }));
    on_row_activated(list_, [this] { receive(); });
}

void OrderBook::build_lines(QVBoxLayout* layout) {
    auto* page = layout->parentWidget();
    detail_title_ = label(page, "", "section-title");
    layout->addWidget(detail_title_);

    lines_ = data_table(
        page,
        {{"Part number", 120},
         {"Description", 250},
         {"Ordered", 75, true},
         {"Received", 75, true},
         {"Due", 65, true},
         {"Unit cost", 80, true},
         {"Value", 85, true}},
        "Select an order to see its parts."
    );
    lines_->setObjectName("orderDetail");
    stretch_column(lines_, 1);
    layout->addWidget(lines_, 2);
}

void OrderBook::build_actions(QVBoxLayout* layout) {
    auto* page = layout->parentWidget();
    auto* actions = action_bar(layout);

    actions->addWidget(button(page, "Close", [this] { reject(); }));
    actions->addWidget(shortcut_button(page, "Suppliers  F6", [this] {
        supplier_maintenance(this, store_);
    }));
    cancel_ = shortcut_button(page, "Cancel order  F8", [this] { cancel(); }, "danger");
    actions->addWidget(cancel_);
    actions->addStretch();

    count_ = label(page, "", "hint");
    actions->addWidget(count_);
    receive_ = shortcut_button(page, "Receive  F4", [this] { receive(); });
    actions->addWidget(receive_);
    actions->addWidget(shortcut_button(page, "New order  F2", [this] { start_order(); }, "primary"));
}

void OrderBook::connect_filters() {
    connect(view_, &QComboBox::currentIndexChanged, this, guarded(this, [this] { refresh(); }));
    on_key_press(search_, [this](int key) { return move_to_list(key); });
}

bool OrderBook::is_incoming() const {
    return view_->currentIndex() != 2;
}

std::string OrderBook::selected_number() const {
    const int row = selected_row(list_);
    if (row < 0 || row >= static_cast<int>(orders_.size())) {
        return {};
    }
    return orders_[row].number;
}

int OrderBook::order_row(const std::string& number) const {
    const auto order = std::ranges::find(orders_, number, &OrderSummary::number);
    return order == orders_.end() ? -1 : static_cast<int>(order - orders_.begin());
}

void OrderBook::show_order(const std::string& number) {
    const bool is_ours = store_.order(number).branch == store_.branch().code;
    view_->setCurrentIndex(is_ours ? 1 : 2);
    search_->replace_text(to_qstring(number));
}

void OrderBook::show_all_customers() {
    customer_.clear();
    refresh();
}

bool OrderBook::move_to_list(int key) {
    if (key != Qt::Key_Down || data_rows(list_) == 0) {
        return false;
    }
    list_->setFocus();
    select_row(list_, std::max(0, selected_row(list_)));
    return true;
}

void OrderBook::refresh() {
    const auto previous_number = selected_number();
    customer_note_->setText(to_qstring("For " + customer_));
    customer_note_->setVisible(!customer_.empty());
    clear_customer_->setVisible(!customer_.empty());

    const auto search = trimmed_string(search_->text().simplified());
    const bool is_open_only = view_->currentIndex() == 0;
    orders_ = store_.orders(search, is_incoming(), is_open_only, customer_, order_limit);

    std::vector<QStringList> rows;
    for (const auto& order : orders_) {
        rows.push_back(row_values(order));
    }
    list_->horizontalHeaderItem(2)->setText(is_incoming() ? "From" : "Requested by");
    set_rows(list_, rows);
    select_row(list_, std::max(0, order_row(previous_number)));

    count_->setText(
        orders_.size() >= order_limit ? QString("Showing the newest %1 orders").arg(order_limit)
                                      : QString("%1 orders").arg(orders_.size())
    );
    show_selected_order();
}

QStringList OrderBook::row_values(const OrderSummary& order) const {
    const bool is_from_supplier = order.kind == "SUPPLIER";
    return {
        to_qstring(order.number),
        is_from_supplier ? "Supplier" : "Branch",
        to_qstring(is_incoming() ? order.source + "  " + order.source_name : order.branch),
        to_qstring(order.reference),
        to_qstring(order.customer),
        to_qstring(order.date),
        to_qstring(order.due_date),
        QString::number(order.lines),
        QString::number(order.outstanding),
        is_from_supplier ? to_qstring(money(order.value)) : "",
        status_caption(order.status)
    };
}

void OrderBook::show_selected_order() {
    const auto number = selected_number();
    if (number.empty()) {
        clear_lines();
        return;
    }

    const auto order = store_.order(number);
    show_lines(order);

    const bool is_open = order.status == "OPEN" || order.status == "PART";
    receive_->setEnabled(is_incoming() && is_open);
    cancel_->setEnabled(is_incoming() && is_open);
}

void OrderBook::show_lines(const Order& order) {
    std::vector<QStringList> rows;
    for (const auto& line : order.lines) {
        rows.push_back(
            {to_qstring(line.part),
             to_qstring(line.description),
             QString::number(line.quantity),
             QString::number(line.received),
             QString::number(line.quantity - line.received),
             line.unit_cost ? to_qstring(money(line.unit_cost)) : "",
             line.unit_cost ? to_qstring(money(line.unit_cost * line.quantity)) : ""}
        );
    }
    set_rows(lines_, rows);

    const std::string kind = order.kind == "SUPPLIER" ? "Purchase order to " : "Branch order on ";
    const auto comments = order.comments.empty() ? "" : "  ·  " + order.comments;
    detail_title_->setText(to_qstring(
        order.number + "  ·  " + kind + order.source + " " + order.source_name + "  ·  by " +
        order.operator_code + comments
    ));
}

void OrderBook::clear_lines() {
    set_rows(lines_, {});
    detail_title_->setText("Order lines");
    receive_->setEnabled(false);
    cancel_->setEnabled(false);
}

void OrderBook::start_order() {
    const auto number = new_order(this, store_, "", customer_);
    if (!number) {
        return;
    }

    view_->setCurrentIndex(0);
    search_->replace_text({});
    refresh();
    select_row(list_, order_row(*number));
}

void OrderBook::receive() {
    if (!receive_->isEnabled()) {
        return;
    }

    ReceiveOrder dialog(this, store_, store_.order(selected_number()));
    if (dialog.exec() == QDialog::Accepted) {
        refresh();
    }
}

void OrderBook::cancel() {
    if (!cancel_->isEnabled()) {
        return;
    }

    const auto number = selected_number();
    const auto question = to_qstring(
        "Cancel " + number +
        "?\n\nParts already received stay in stock; everything still due comes off order."
    );
    if (ask(this, "Cancel order", question) != Answer::yes) {
        return;
    }

    store_.cancel_order(number);
    refresh();
}

void order_book(QWidget*, TradingStore& store, const std::string& customer, const std::string& number) {
    (new OrderBook(store, customer, number))->open_window();
}
}
