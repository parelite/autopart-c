#include "shell/recent_documents.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/data_table.h"
#include "style/label.h"
#include "style/text_conversion.h"

#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>

namespace autopart::app {
RecentDocuments::RecentDocuments(QWidget* parent, TradingStore& store)
    : QWidget(parent), store_(store), table_(build_table()) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    layout->addLayout(build_heading());
    layout->addWidget(table_, 1);
}

QHBoxLayout* RecentDocuments::build_heading() {
    auto* hint = label(this, "Enter or double-click opens the document", "hint");
    hint->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto* heading = new QHBoxLayout;
    heading->addWidget(label(this, "Recent documents", "section-title"), 1);
    heading->addWidget(hint, 1);
    return heading;
}

QTableWidget* RecentDocuments::build_table() {
    auto* table = data_table(
        this,
        {{"Document", 130},
         {"Branch", 80},
         {"Type", 90},
         {"Customer", 100},
         {"Date", 100},
         {"Order", 100},
         {"Total (USD)", 110, true},
         {"Outstanding (USD)", 140, true}},
        "No documents yet. Completed sales appear here."
    );
    table->setObjectName("recentDocuments");
    stretch_column(table, 5);
    on_row_activated(table, [this] { open_selected(); });
    return table;
}

void RecentDocuments::refresh() {
    numbers_.clear();
    std::vector<QStringList> rows;

    for (const auto& document : store_.documents("", "", 12)) {
        numbers_.push_back(document.number);
        rows.push_back(
            {to_qstring(document.number),
             to_qstring(document.branch),
             to_qstring(document.type),
             to_qstring(document.customer),
             to_qstring(document.date),
             to_qstring(document.order_reference),
             to_qstring(money(document.total)),
             to_qstring(money(document.outstanding))}
        );
    }
    set_rows(table_, rows);
}

void RecentDocuments::open_selected() {
    const int row = selected_row(table_);
    if (row >= 0) {
        invoice_inquiry(window(), store_, numbers_.at(row));
    }
}
}
