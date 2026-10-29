#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <string>
#include <vector>

class QLineEdit;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class ProductMaintenance : public Window {
public:
    ProductMaintenance(TradingStore& store, const std::string& number);

private:
    TradingStore& store_;
    std::vector<QLineEdit*> fields_;

    void show_part(const std::string& number);
    void build_details(QVBoxLayout* layout, const Part& part);
    void build_stock(QVBoxLayout* layout, const Part& part);
    void build_holdings(QVBoxLayout* layout, const Part& part);
    void build_stock_actions(QVBoxLayout* layout, bool is_saved);

    Part saved_part(const std::string& number);
    std::string entered(int field_index) const;
    void save();
    void find();
    void adjust_stock();
    void open_bin_card();
};
}
