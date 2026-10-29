#include "inquiries/stock_summary.h"
#include "storage/trading_store.h"
#include "style/summary_bar.h"
#include "style/text_conversion.h"

#include <QDate>
#include <QLabel>

namespace autopart::app {
namespace {
int quantity_on_order(const std::vector<Movement>& movements) {
    int quantity = 0;
    for (const auto& movement : movements) {
        if (movement.type == "PORD") {
            quantity += movement.quantity;
        }
    }
    return quantity;
}

int stock_elsewhere(TradingStore& store, const std::string& part_number) {
    int quantity = 0;
    for (const auto& holding : store.branch_stocks(part_number)) {
        if (holding.branch != store.branch().code) {
            quantity += holding.stock;
        }
    }
    return quantity;
}

int net_sold(const std::vector<Movement>& movements, const QDate& first_date, const QDate& last_date) {
    const auto first = trimmed_string(first_date.toString("yyyy-MM-dd"));
    const auto last = trimmed_string(last_date.toString("yyyy-MM-dd"));

    int quantity = 0;
    for (const auto& movement : movements) {
        const bool is_sale_or_credit = movement.type == "ISS" || movement.type == "CRN";
        if (is_sale_or_credit && movement.date >= first && movement.date <= last) {
            quantity -= movement.quantity;
        }
    }
    return quantity;
}
}

StockSummary::StockSummary(QVBoxLayout* layout) {
    auto* figures = summary_bar(layout);

    in_stock_ = summary_value(figures, "In stock · each", {}, true);
    in_stock_->setObjectName("stockAvailable");
    on_order_ = summary_value(figures, "On purchase order");
    elsewhere_ = summary_value(figures, "At other branches");
    elsewhere_->setObjectName("stockElsewhere");
    sold_last_year_ = summary_value(figures, "Net sold · last 12 months");
    sold_this_year_ = summary_value(figures, "Net sold · year to date");
}

void StockSummary::show(TradingStore& store, const Part& part, const std::vector<Movement>& movements) {
    const auto now = QDate::fromString(to_qstring(today()), "yyyy-MM-dd");
    const auto last_year_start = now.addYears(-1).addDays(1);
    const QDate this_year_start(now.year(), 1, 1);

    in_stock_->setText(QString::number(part.stock));
    on_order_->setText(QString::number(quantity_on_order(movements)));
    elsewhere_->setText(QString::number(stock_elsewhere(store, part.number)));
    sold_last_year_->setText(QString::number(net_sold(movements, last_year_start, now)));
    sold_this_year_->setText(QString::number(net_sold(movements, this_year_start, now)));
}
}
