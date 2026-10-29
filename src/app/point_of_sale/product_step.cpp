#include "point_of_sale/product_step.h"
#include "point_of_sale/branch_stocks.h"
#include "point_of_sale/line_grid.h"
#include "point_of_sale/pricing_panel.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/label.h"
#include "style/summary_bar.h"
#include "style/text_conversion.h"

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

namespace autopart::app {
ProductStep::ProductStep(QWidget* parent, TradingStore& store, SaleDraft& draft)
    : SaleStep(parent), store_(store), draft_(draft) {
    build_customer_band();
    build_lines();
    build_totals();
    build_part_panels();

    lines_->refresh();
    if (!draft_.lines.empty()) {
        show_part(draft_.lines.back().part);
    }
    lines_->select_new_line();
}

void ProductStep::build_customer_band() {
    const auto customer = store_.customer(draft_.customer);

    auto* band = new QFrame(this);
    band->setProperty("role", "customer-band");
    content()->addWidget(band);

    auto* band_layout = new QHBoxLayout(band);
    band_layout->setContentsMargins(14, 8, 14, 8);
    band_layout->setSpacing(10);

    const auto add_caption = [band, band_layout](const QString& caption) {
        band_layout->addWidget(label(band, caption, "band-caption"));
    };
    const auto add_text = [band, band_layout](const std::string& text) {
        band_layout->addWidget(label(band, to_qstring(text), "band-value"));
    };

    add_caption("Customer");
    add_text(customer.code + "  " + customer.name);
    add_caption("USD");
    band_layout->addStretch();
    add_caption("Selling level");
    add_text("Level 1");
    band_layout->addSpacing(12);
    add_caption("Operator");
    add_text(draft_.operator_code);
    band_layout->addSpacing(12);
    add_caption("Branch");
    add_text(store_.branch().code);
}

void ProductStep::build_lines() {
    const LineGrid::Events events{
        [this] { show_totals(); }, [this](const std::string& part) { show_part(part); }
    };
    lines_ = new LineGrid(this, store_, draft_, events);
    content()->addWidget(lines_, 1);
}

void ProductStep::build_totals() {
    auto* totals = summary_bar(content());
    auto* bar = totals->parentWidget();
    totals->setContentsMargins(14, 6, 14, 6);
    totals->setSpacing(8);

    line_count_ = label(bar, "", "hint");
    goods_ = label(bar, "", "field-label");
    tax_ = label(bar, "", "field-label");
    total_ = label(bar, "", "total");
    total_->setObjectName("saleTotal");

    totals->addWidget(line_count_);
    totals->addStretch();
    totals->addWidget(label(bar, "Goods", "hint"));
    totals->addWidget(goods_);
    totals->addSpacing(18);
    totals->addWidget(label(bar, "Tax", "hint"));
    totals->addWidget(tax_);
    totals->addSpacing(28);
    totals->addWidget(label(bar, "Total (USD)", "field-label"));
    totals->addWidget(total_);
}

void ProductStep::build_part_panels() {
    auto* panels = new QHBoxLayout;
    panels->setSpacing(12);
    content()->addLayout(panels);

    pricing_ = new PricingPanel(this, store_, [this](const QString& price) { lines_->use_price(price); });
    panels->addWidget(pricing_->section(), 3);

    branch_stocks_ = new BranchStocks(this, store_);
    panels->addWidget(branch_stocks_->section(), 1);
}

void ProductStep::show_totals() {
    const auto totals = total_lines(draft_.lines);
    goods_->setText(to_qstring(money(totals.goods)));
    tax_->setText(to_qstring(money(totals.tax)));
    total_->setText(to_qstring(money(totals.total)));

    const auto line_count = draft_.lines.size();
    if (line_count == 0) {
        line_count_->setText("No lines yet");
        return;
    }
    line_count_->setText(QString("%1 line%2").arg(line_count).arg(line_count == 1 ? "" : "s"));
}

void ProductStep::show_part(const std::string& number) {
    const auto part = store_.part(number);
    pricing_->show_part(part, draft_.customer);
    branch_stocks_->show_part(part.number);
}

void ProductStep::capture() {
    lines_->apply_edits();
}

void ProductStep::focus_entry() {
    lines_->focus_part();
}

void ProductStep::search() {
    if (const auto number = choose_part(window(), store_)) {
        lines_->load_part(*number);
    }
}

void ProductStep::remove_line() {
    lines_->remove_line();
}

std::string ProductStep::selected_part() const {
    return lines_->selected_part();
}

std::string ProductStep::typed_part() const {
    return lines_->typed_part();
}

QString ProductStep::last_sale() const {
    return pricing_->last_sale();
}
}
