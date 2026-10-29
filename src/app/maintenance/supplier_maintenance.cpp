#include "maintenance/supplier_maintenance.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/input.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/record_form.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QGridLayout>
#include <QLineEdit>
#include <QVBoxLayout>

namespace autopart::app {
SupplierMaintenance::SupplierMaintenance(QWidget* owner, TradingStore& store, const std::string& code)
    : Window(owner, "Supplier maintenance", 820, 560), store_(store) {
    setObjectName("supplierMaintenance");
    show_supplier(code);
}

void SupplierMaintenance::show_supplier(const std::string& code) {
    auto* layout = page_layout(reset_body());
    page_description(layout, "The companies this business orders parts from.");

    build_details(layout, saved_supplier(code));
    layout->addStretch();
    record_actions(
        layout, this, "supplier", {[this] { find(); }, [this] { show_supplier({}); }, [this] { save(); }}
    );

    show_body();
    focus_field(fields_.front());
}

void SupplierMaintenance::build_details(QVBoxLayout* layout, const Supplier& supplier) {
    auto* details =
        section(layout->parentWidget(), supplier.code.empty() ? "New supplier" : "Supplier details");
    auto* grid = new QGridLayout(details);
    grid->setHorizontalSpacing(14);

    fields_ = record_fields(
        grid,
        {{"Supplier code", supplier.code},
         {"Supplier name", supplier.name},
         {"Address", supplier.address},
         {"City", supplier.city},
         {"Postcode", supplier.postcode},
         {"Telephone", supplier.telephone},
         {"Email", supplier.email},
         {"Our account number", supplier.account_reference}}
    );
    fields_.front()->setObjectName("supplierCode");
    layout->addWidget(details);
}

Supplier SupplierMaintenance::saved_supplier(const std::string& code) {
    try {
        return store_.supplier(code);
    } catch (const std::exception&) {
        return {};
    }
}

std::string SupplierMaintenance::entered(int field_index) const {
    return trimmed_string(fields_.at(field_index)->text());
}

void SupplierMaintenance::save() {
    store_.save_supplier({
        .code = entered(0),
        .name = entered(1),
        .address = entered(2),
        .city = entered(3),
        .postcode = entered(4),
        .telephone = entered(5),
        .email = entered(6),
        .account_reference = entered(7),
    });
    inform(this, "Supplier saved.");
}

void SupplierMaintenance::find() {
    if (const auto code = choose_supplier(this, store_)) {
        show_supplier(*code);
    }
}

void supplier_maintenance(QWidget* owner, TradingStore& store, const std::string& code) {
    (new SupplierMaintenance(owner, store, code))->open_window();
}
}
