#include "orders/receive_order.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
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
#include <QVBoxLayout>

namespace autopart::app {
ReceiveOrder::ReceiveOrder(QWidget* owner, TradingStore& store, const Order& order)
    : Window(owner, "Receive order", 860, 620), store_(store), order_(order) {
    setObjectName("receiveOrder");

    auto* layout = page_layout(body());
    build_description(layout);
    build_lines(layout);
    build_hint(layout);
    build_actions(layout);
    focus_first_due();
}

void ReceiveOrder::build_description(QVBoxLayout* layout) {
    const auto reference = order_.reference.empty() ? "" : "  |  Ref " + order_.reference;
    page_description(
        layout, to_qstring(order_.number + "  |  " + order_.source + " " + order_.source_name + reference)
    );
}

void ReceiveOrder::build_lines(QVBoxLayout* layout) {
    auto* lines = section(
        layout->parentWidget(),
        is_from_supplier() ? "Delivery from the supplier" : "Stock arriving from " + to_qstring(order_.source)
    );
    auto* grid = new QGridLayout(lines);
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(4);

    add_headings(grid);
    for (const auto& line : order_.lines) {
        add_line(grid, line);
    }

    grid->setColumnStretch(1, 1);
    grid->setRowStretch(static_cast<int>(order_.lines.size()) + 1, 1);
    layout->addWidget(lines, 1);
}

void ReceiveOrder::add_headings(QGridLayout* grid) {
    const QStringList headings{"Part number", "Description", "Ordered", "Received", "Due", "Receive now"};

    for (int column = 0; column < headings.size(); ++column) {
        auto* heading = label(grid->parentWidget(), headings[column], "field-label");
        if (column >= 2) {
            heading->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        }
        grid->addWidget(heading, 0, column);
    }
}

void ReceiveOrder::add_line(QGridLayout* grid, const OrderLine& line) {
    auto* lines = grid->parentWidget();
    const int row = static_cast<int>(quantities_.size()) + 1;
    const int due = line.quantity - line.received;

    grid->addWidget(label(lines, to_qstring(line.part)), row, 0);
    grid->addWidget(label(lines, to_qstring(line.description)), row, 1);

    int column = 2;
    for (const int units : {line.quantity, line.received, due}) {
        auto* figure = label(lines, QString::number(units));
        figure->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        grid->addWidget(figure, row, column);
        ++column;
    }

    auto* quantity = input(lines, QString::number(due), due == 0);
    quantity->setObjectName(QString("receive%1").arg(row));
    quantity->setAccessibleName("Receive now " + to_qstring(line.part));
    quantity->setAlignment(Qt::AlignRight);
    quantity->setMaximumWidth(110);
    enter_moves_on(quantity);
    grid->addWidget(quantity, row, column);
    quantities_.push_back(quantity);
}

void ReceiveOrder::build_hint(QVBoxLayout* layout) {
    const auto hint =
        is_from_supplier()
            ? "Received stock goes into this branch and comes off order. Anything still due stays on order."
            : "Received stock moves out of " + order_.source +
                  " and into this branch. Anything still due stays on order.";
    layout->addWidget(label(layout->parentWidget(), to_qstring(hint), "hint"));
}

void ReceiveOrder::build_actions(QVBoxLayout* layout) {
    auto* page = layout->parentWidget();
    auto* actions = action_bar(layout);

    actions->addWidget(button(page, "Cancel", [this] { reject(); }));
    actions->addWidget(button(page, "Clear all", [this] { clear_quantities(); }));
    actions->addStretch();
    actions->addWidget(shortcut_button(page, "Book in  F2", [this] { submit(); }, "primary"));
}

bool ReceiveOrder::is_from_supplier() const {
    return order_.kind == "SUPPLIER";
}

void ReceiveOrder::focus_first_due() {
    for (auto* quantity : quantities_) {
        if (!quantity->isReadOnly()) {
            focus_field(quantity);
            return;
        }
    }
}

void ReceiveOrder::clear_quantities() {
    for (auto* quantity : quantities_) {
        if (!quantity->isReadOnly()) {
            quantity->setText("0");
        }
    }
}

void ReceiveOrder::submit() {
    std::vector<Receipt> receipts;
    int line_number = 0;

    for (const auto* quantity : quantities_) {
        ++line_number;
        const auto typed = trimmed_string(quantity->text());
        if (quantity->isReadOnly() || typed.empty() || typed == "0") {
            continue;
        }
        receipts.push_back({line_number, parse_quantity(typed)});
    }

    store_.receive_order(order_.number, receipts);
    accept();
}
}
