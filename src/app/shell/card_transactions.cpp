#include "shell/card_transactions.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/text_conversion.h"

namespace autopart::app {
void card_transactions(QWidget* owner, TradingStore& store) {
    std::vector<QStringList> rows;
    for (const auto& payment : store.card_payments(500)) {
        rows.push_back(
            {to_qstring(payment.document),
             to_qstring(payment.date),
             to_qstring(payment.method),
             to_qstring(money(payment.amount))}
        );
    }

    choose_row(
        owner,
        "Simulated card transactions",
        {{"Document", 150}, {"Date", 130}, {"Payment method", 300}, {"Amount (USD)", 150, true}},
        rows
    );
}
}
