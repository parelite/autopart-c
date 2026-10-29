#pragma once

#include "sales/sale.h"

#include <vector>

class QLabel;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class StockSummary {
public:
    explicit StockSummary(QVBoxLayout* layout);

    void show(TradingStore& store, const Part& part, const std::vector<Movement>& movements);

private:
    QLabel* in_stock_;
    QLabel* on_order_;
    QLabel* elsewhere_;
    QLabel* sold_last_year_;
    QLabel* sold_this_year_;
};
}
