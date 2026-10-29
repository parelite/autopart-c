#include "point_of_sale/branch_stocks.h"
#include "storage/trading_store.h"
#include "style/data_table.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace autopart::app {
BranchStocks::BranchStocks(QWidget* parent, TradingStore& store)
    : QObject(parent), store_(store), section_(app::section(parent, "Branch stocks")) {
    section_->setMinimumWidth(250);

    const int visible_row_count = std::clamp(static_cast<int>(store_.branches().size()), 3, 5);
    holdings_ = data_table(section_, {{"Branch", 60}, {"Free", 50, true}, {"Bin", 60}}, "-");
    holdings_->setObjectName("branchStocks");
    holdings_->setFixedHeight(30 + visible_row_count * 22);

    auto* layout = new QVBoxLayout(section_);
    layout->addWidget(holdings_);
    layout->addStretch();
}

void BranchStocks::show_part(const std::string& number) {
    std::vector<QStringList> rows;
    for (const auto& holding : store_.branch_stocks(number)) {
        rows.push_back(
            {to_qstring(holding.branch), QString::number(holding.stock), to_qstring(holding.location)}
        );
    }
    set_rows(holdings_, rows);
}
}
