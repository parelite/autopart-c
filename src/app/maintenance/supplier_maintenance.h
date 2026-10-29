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
class SupplierMaintenance : public Window {
public:
    SupplierMaintenance(QWidget* owner, TradingStore& store, const std::string& code);

private:
    TradingStore& store_;
    std::vector<QLineEdit*> fields_;

    void show_supplier(const std::string& code);
    void build_details(QVBoxLayout* layout, const Supplier& supplier);

    Supplier saved_supplier(const std::string& code);
    std::string entered(int field_index) const;
    void save();
    void find();
};
}
