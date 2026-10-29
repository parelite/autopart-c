#include "maintenance/product_maintenance.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/button.h"
#include "style/data_table.h"
#include "style/input.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/record_form.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace autopart::app {
ProductMaintenance::ProductMaintenance(TradingStore& store, const std::string& number)
    : Window(home, "Product and prices", 950, 760), store_(store) {
    setObjectName("productMaintenance");
    show_part(number);
}

void ProductMaintenance::show_part(const std::string& number) {
    const auto part = saved_part(number);
    auto* layout = page_layout(reset_body());
    page_description(layout, "Maintain the part record, selling prices and tax rate.");

    build_details(layout, part);
    build_stock(layout, part);
    layout->addStretch();
    record_actions(
        layout, this, "product", {[this] { find(); }, [this] { show_part({}); }, [this] { save(); }}
    );

    show_body();
    focus_field(fields_.front());
}

void ProductMaintenance::build_details(QVBoxLayout* layout, const Part& part) {
    auto* details = section(layout->parentWidget(), "Product details");
    auto* grid = new QGridLayout(details);
    grid->setSpacing(16);

    fields_ = record_fields(
        grid,
        {{"Part number", part.number},
         {"Description", part.description},
         {to_qstring("Bin location at " + store_.branch().code), part.location},
         {"Selling price (USD)", money(part.price)},
         {"List price (USD)", money(part.list_price)},
         {"Tax rate %", percentage(part.tax_basis_points)}}
    );
    for (const int figure_index : {3, 4, 5}) {
        fields_[figure_index]->setAlignment(Qt::AlignRight);
    }
    layout->addWidget(details);
}

void ProductMaintenance::build_stock(QVBoxLayout* layout, const Part& part) {
    auto* stock = section(layout->parentWidget(), "Stock by branch");
    auto* stock_layout = new QVBoxLayout(stock);

    stock_layout->addWidget(label(
        stock, to_qstring(std::to_string(part.stock) + " each in stock at " + store_.branch().code), "value"
    ));
    build_holdings(stock_layout, part);
    stock_layout->addWidget(label(
        stock,
        "Use Adjust stock to record a quantity change at this branch with a reason. The bin card keeps "
        "each branch's movement history.",
        "hint"
    ));
    build_stock_actions(stock_layout, !part.number.empty());
    layout->addWidget(stock);
}

void ProductMaintenance::build_holdings(QVBoxLayout* layout, const Part& part) {
    auto* holdings = data_table(
        layout->parentWidget(),
        {{"Branch", 80}, {"Name", 150}, {"Bin", 80}, {"Free stock", 100, true}},
        "Save the part to see its stock at each branch."
    );
    holdings->setObjectName("branchHoldings");

    std::vector<QStringList> rows;
    if (!part.number.empty()) {
        for (const auto& holding : store_.branch_stocks(part.number)) {
            rows.push_back(
                {to_qstring(holding.branch),
                 to_qstring(holding.name),
                 to_qstring(holding.location),
                 QString::number(holding.stock)}
            );
        }
    }
    set_rows(holdings, rows);
    fit_height_to_rows(holdings, std::max(2, static_cast<int>(rows.size())));
    layout->addWidget(holdings);
}

void ProductMaintenance::build_stock_actions(QVBoxLayout* layout, bool is_saved) {
    auto* stock = layout->parentWidget();
    auto* adjust = button(stock, "Adjust stock", [this] { adjust_stock(); });
    auto* bin_card = shortcut_button(stock, "Open bin card  F7", [this] { open_bin_card(); });
    adjust->setEnabled(is_saved);
    bin_card->setEnabled(is_saved);

    auto* actions = new QHBoxLayout;
    actions->addWidget(adjust);
    actions->addWidget(bin_card);
    actions->addStretch();
    layout->addLayout(actions);
}

Part ProductMaintenance::saved_part(const std::string& number) {
    try {
        return store_.part(number);
    } catch (const std::exception&) {
        return {};
    }
}

std::string ProductMaintenance::entered(int field_index) const {
    return trimmed_string(fields_.at(field_index)->text());
}

void ProductMaintenance::save() {
    store_.save_part({
        .number = entered(0),
        .description = entered(1),
        .location = entered(2),
        .price = parse_money(entered(3)),
        .list_price = parse_money(entered(4)),
        .tax_basis_points = static_cast<int>(parse_money(entered(5))),
    });
    inform(this, "Product and prices saved.");
}

void ProductMaintenance::find() {
    if (const auto number = choose_part(this, store_)) {
        show_part(*number);
    }
}

void ProductMaintenance::adjust_stock() {
    const auto number = store_.part(entered(0)).number;

    if (stock_adjustment(this, store_, number)) {
        show_part(number);
    }
}

void ProductMaintenance::open_bin_card() {
    bin_card(this, store_, store_.part(entered(0)).number);
}

void product_maintenance(QWidget*, TradingStore& store, const std::string& number) {
    (new ProductMaintenance(store, number))->open_window();
}
}
