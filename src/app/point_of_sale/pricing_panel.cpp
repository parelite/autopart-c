#include "point_of_sale/pricing_panel.h"
#include "storage/trading_store.h"
#include "style/data_table.h"
#include "style/label.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QLabel>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

#include <utility>

namespace autopart::app {
namespace {
QLabel* figure(QHBoxLayout* layout, const QString& caption) {
    auto* parent = layout->parentWidget();
    auto* block = new QVBoxLayout;
    block->setSpacing(1);
    layout->addLayout(block);

    auto* amount = label(parent, "-", "stat-value");
    block->addWidget(label(parent, caption, "stat-caption"));
    block->addWidget(amount);
    return amount;
}
}

PricingPanel::PricingPanel(
    QWidget* parent, TradingStore& store, std::function<void(const QString& price)> choose_price
)
    : QObject(parent),
      store_(store),
      section_(app::section(parent, "Pricing details")),
      choose_price_(std::move(choose_price)) {
    auto* layout = new QVBoxLayout(section_);
    layout->setSpacing(8);

    title_ = label(section_, "Enter a part number in the grid to see its prices and stock.", "hint");
    title_->setObjectName("pricingTitle");
    layout->addWidget(title_);

    auto* row = new QHBoxLayout;
    row->setSpacing(16);
    layout->addLayout(row);
    build_prices(row);
    build_figures(row);

    last_sale_ = label(section_, "", "part-note");
    last_sale_->setObjectName("lastSold");
    last_sale_->hide();
    layout->addWidget(last_sale_);
}

void PricingPanel::build_prices(QHBoxLayout* row) {
    prices_ = data_table(
        row->parentWidget(),
        {{"Qty", 48, true},
         {"List", 70, true},
         {"Disc", 56, true},
         {"Exc Tax", 80, true},
         {"Inc Tax", 80, true},
         {"Terms", 90}},
        "No part selected."
    );
    fit_height_to_rows(prices_, 3);
    on_row_activated(prices_, [this] { choose_selected_price(); });
    row->addWidget(prices_, 1);
}

void PricingPanel::build_figures(QHBoxLayout* row) {
    auto* column = new QVBoxLayout;
    row->addLayout(column);

    auto* figures = new QHBoxLayout;
    figures->setSpacing(20);
    column->addLayout(figures);
    column->addStretch();

    free_stock_ = figure(figures, "Free stock");
    free_stock_->setObjectName("freeStock");
    location_ = figure(figures, "Location");
    list_price_ = figure(figures, "List price");
    tax_rate_ = figure(figures, "Tax rate");
}

void PricingPanel::show_part(const Part& part, const std::string& customer) {
    show_title(part);
    show_prices(part);

    free_stock_->setText(QString::number(part.stock));
    location_->setText(to_qstring(part.location));
    list_price_->setText(to_qstring(money(part.list_price)));
    tax_rate_->setText(to_qstring(percentage(part.tax_basis_points) + "%"));

    show_last_sale(part, customer);
}

QString PricingPanel::last_sale() const {
    return last_sale_->text();
}

void PricingPanel::show_title(const Part& part) {
    title_->setText(to_qstring(part.number + "  " + part.description));
    title_->setProperty("role", "field-label");
    title_->style()->unpolish(title_);
    title_->style()->polish(title_);
}

void PricingPanel::show_prices(const Part& part) {
    std::vector<QStringList> rows;
    int level = 1;

    for (const Money price : selling_prices(part)) {
        const auto line =
            price_line({part.number, part.description, part.location, 1, price, 0, part.tax_basis_points});
        rows.push_back(
            {"1",
             to_qstring(money(part.list_price)),
             "",
             to_qstring(money(price)),
             to_qstring(money(line.net + line.tax)),
             QString("Level %1").arg(level++)}
        );
    }
    set_rows(prices_, rows);
}

void PricingPanel::show_last_sale(const Part& part, const std::string& customer) {
    last_sale_->clear();
    last_sale_->hide();

    const auto sale = store_.last_sale(customer, part.number);
    if (!sale) {
        return;
    }
    last_sale_->setText(to_qstring(
        "Last sold  " + sale->date + "   Doc " + sale->document + "   Qty " + std::to_string(sale->quantity) +
        "   Unit price " + money(sale->unit_price) + " USD"
    ));
    last_sale_->show();
}

std::vector<Money> PricingPanel::selling_prices(const Part& part) const {
    if (store_.is_demo() && part.number == "DENPAD001") {
        return {part.price, 1333, 1429};
    }
    return {part.price};
}

void PricingPanel::choose_selected_price() {
    const int row = selected_row(prices_);
    if (row >= 0) {
        choose_price_(prices_->item(row, 3)->text());
    }
}
}
