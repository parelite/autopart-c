#pragma once

#include "point_of_sale/sale_step.h"
#include "sales/sale.h"

#include <string>

class QLabel;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class BranchStocks;
class LineGrid;
class PricingPanel;

class ProductStep : public SaleStep {
public:
    ProductStep(QWidget* parent, TradingStore& store, SaleDraft& draft);

    void capture() override;
    void focus_entry() override;
    void search() override;

    void remove_line();
    std::string selected_part() const;
    std::string typed_part() const;
    QString last_sale() const;

private:
    TradingStore& store_;
    SaleDraft& draft_;
    LineGrid* lines_ = nullptr;
    QLabel* line_count_ = nullptr;
    QLabel* goods_ = nullptr;
    QLabel* tax_ = nullptr;
    QLabel* total_ = nullptr;
    PricingPanel* pricing_ = nullptr;
    BranchStocks* branch_stocks_ = nullptr;

    void build_customer_band();
    void build_lines();
    void build_totals();
    void build_part_panels();
    void show_totals();
    void show_part(const std::string& number);
};
}
