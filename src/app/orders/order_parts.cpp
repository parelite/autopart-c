#include "orders/order_parts.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/button.h"
#include "style/data_table.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace autopart::app {
OrderParts::OrderParts(
    QWidget* page, TradingStore& store, const std::string& part, std::function<void()> changed
)
    : QObject(page), store_(store), changed_(std::move(changed)), section_(app::section(page, "Parts")) {
    auto* layout = new QVBoxLayout(section_);
    build_entry(layout, part);
    build_list(layout);
    connect_entry();

    if (!part.empty()) {
        prefill_cost();
    }
}

void OrderParts::build_entry(QVBoxLayout* layout, const std::string& part) {
    part_ = input(section_, to_qstring(part));
    part_->setObjectName("orderPart");
    part_->setPlaceholderText("Part number");
    uppercase(part_);

    quantity_ = input(section_, "1");
    quantity_->setObjectName("orderQuantity");
    quantity_->setAlignment(Qt::AlignRight);

    cost_ = input(section_);
    cost_->setObjectName("orderCost");
    cost_->setAlignment(Qt::AlignRight);
    cost_->setPlaceholderText("0.00");
    cost_field_ = form_field(section_, "Unit cost (USD)", cost_);

    auto* add = button(section_, "Add line", [this] { add_line(); });
    auto* remove = shortcut_button(section_, "Remove line  F3", [this] { remove_line(); });

    auto* entry = new QHBoxLayout;
    entry->addWidget(form_field(section_, "Part number", part_), 3);
    entry->addWidget(form_field(section_, "Quantity", quantity_), 1);
    entry->addWidget(cost_field_, 1);
    entry->addWidget(add, 0, Qt::AlignBottom);
    entry->addWidget(remove, 0, Qt::AlignBottom);
    layout->addLayout(entry);
}

void OrderParts::build_list(QVBoxLayout* layout) {
    list_ = data_table(
        section_,
        {{"Part number", 120},
         {"Description", 230},
         {"Quantity", 70, true},
         {"Unit cost", 80, true},
         {"Value", 80, true},
         {"Stock here", 80, true},
         {"Free there", 80, true}},
        "No parts yet. Enter a part number and quantity, then press Enter."
    );
    list_->setObjectName("orderLines");
    stretch_column(list_, 1);
    layout->addWidget(list_, 1);
}

void OrderParts::connect_entry() {
    on_enter(part_, [this] {
        use_part(resolve_part(section_->window(), store_, trimmed_string(part_->text())));
    });
    on_enter(quantity_, [this] { supplying_branch_ ? add_line() : focus_field(cost_); });
    on_enter(cost_, [this] { add_line(); });
}

QString OrderParts::summary() const {
    if (lines_.empty()) {
        return "No lines";
    }

    Money value = 0;
    int unit_count = 0;
    for (const auto& line : lines_) {
        value += line.unit_cost * line.quantity;
        unit_count += line.quantity;
    }

    const auto counts = QString("%1 lines  |  %2 units").arg(lines_.size()).arg(unit_count);
    if (supplying_branch_ || value == 0) {
        return counts;
    }
    return counts + QString("  |  Value %1 USD").arg(to_qstring(money(value)));
}

void OrderParts::supply_from_supplier() {
    supplying_branch_.reset();
    show_supply();
}

void OrderParts::supply_from_branch(const std::string& code) {
    supplying_branch_ = code;
    list_->horizontalHeaderItem(6)->setText(to_qstring("At " + code));
    show_supply();
}

void OrderParts::show_supply() {
    const bool is_from_branch = supplying_branch_.has_value();
    cost_field_->setVisible(!is_from_branch);
    list_->setColumnHidden(3, is_from_branch);
    list_->setColumnHidden(4, is_from_branch);
    list_->setColumnHidden(6, !is_from_branch);
    refresh();
}

void OrderParts::focus_part() {
    focus_field(part_);
}

void OrderParts::find_part() {
    use_part(choose_part(section_->window(), store_, trimmed_string(part_->text())));
}

void OrderParts::use_part(const std::optional<std::string>& number) {
    if (!number) {
        return;
    }
    part_->setText(to_qstring(*number));
    prefill_cost();
    focus_field(quantity_);
}

void OrderParts::prefill_cost() {
    if (supplying_branch_ || !trimmed_string(cost_->text()).empty()) {
        return;
    }

    try {
        const auto cost = store_.last_cost(store_.part(trimmed_string(part_->text())).number);
        if (cost > 0) {
            cost_->setText(to_qstring(money(cost)));
        }
    } catch (const std::exception&) {
    }
}

Money OrderParts::entered_cost() const {
    const auto typed = trimmed_string(cost_->text());
    return supplying_branch_ || typed.empty() ? 0 : parse_money(typed);
}

void OrderParts::add_typed_part() {
    if (!trimmed_string(part_->text()).empty()) {
        add_line();
    }
}

void OrderParts::add_line() {
    const auto typed = trimmed_string(part_->text());
    if (typed.empty()) {
        focus_part();
        return;
    }

    const auto number = resolve_part(section_->window(), store_, typed);
    if (!number) {
        return;
    }

    const auto part = store_.part(*number);
    const int quantity = parse_quantity(trimmed_string(quantity_->text()));
    const Money cost = entered_cost();

    auto line = std::ranges::find(lines_, part.number, &OrderLine::part);
    if (line == lines_.end()) {
        line = lines_.insert(line, {part.number, part.description});
    }
    line->quantity += quantity;
    if (cost > 0) {
        line->unit_cost = cost;
    }
    const int row = static_cast<int>(line - lines_.begin());

    part_->clear();
    quantity_->setText("1");
    cost_->clear();
    refresh();
    select_row(list_, row);
    focus_part();
}

void OrderParts::remove_line() {
    const int row = selected_row(list_);
    if (row < 0) {
        return;
    }

    lines_.erase(lines_.begin() + row);
    refresh();
    select_row(list_, std::min(row, static_cast<int>(lines_.size()) - 1));
}

void OrderParts::refresh() {
    std::vector<QStringList> rows;
    for (const auto& line : lines_) {
        rows.push_back(row_values(line));
    }
    set_rows(list_, rows);
    changed_();
}

QStringList OrderParts::row_values(const OrderLine& line) {
    return {
        to_qstring(line.part),
        to_qstring(line.description),
        QString::number(line.quantity),
        line.unit_cost ? to_qstring(money(line.unit_cost)) : "",
        line.unit_cost ? to_qstring(money(line.unit_cost * line.quantity)) : "",
        QString::number(store_.part(line.part).stock),
        supplying_branch_ ? QString::number(stock_at_supplying_branch(line.part)) : ""
    };
}

int OrderParts::stock_at_supplying_branch(const std::string& part) {
    const auto holdings = store_.branch_stocks(part);
    const auto holding = std::ranges::find(holdings, *supplying_branch_, &BranchStock::branch);
    return holding == holdings.end() ? 0 : holding->stock;
}
}
