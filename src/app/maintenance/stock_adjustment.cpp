#include "maintenance/stock_adjustment.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/combo.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/label.h"
#include "style/page_layout.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

namespace autopart::app {
namespace {
bool is_known_part(TradingStore& store, const std::string& number) {
    try {
        store.part(number);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
}

StockAdjustment::StockAdjustment(QWidget* owner, TradingStore& store, const std::string& number)
    : Window(owner, "Adjust stock", 640, 580), store_(store), number_(number) {
    const auto part = store_.part(number_);
    const auto stock = "Current stock: " + std::to_string(part.stock) + " each  |  Bin " + part.location;

    auto* page = body();
    auto* layout = page_layout(page);
    page_description(layout, to_qstring(part.number + "  |  " + part.description));
    layout->addWidget(label(page, to_qstring(stock), "section-title"));

    direction_ = combo(page, {"Add to stock", "Remove from stock"});
    quantity_ = input(page, "1");
    reason_ = input(page);
    reason_->setPlaceholderText("Reason for the stock change");

    layout->addWidget(form_field(page, "Adjustment", direction_));
    layout->addWidget(form_field(page, "Quantity", quantity_));
    layout->addWidget(form_field(page, "Reason / reference", reason_));
    layout->addWidget(
        label(page, "Posting updates the stock balance and records a movement on the bin card.", "hint")
    );
    layout->addStretch();

    confirm_actions(layout, this, "Post adjustment  F2", [this] { submit(); });
    focus_field(quantity_);
}

void StockAdjustment::submit() {
    const int quantity = parse_quantity(trimmed_string(quantity_->text()));
    const bool is_removal = direction_->currentIndex() == 1;

    store_.adjust_stock(number_, is_removal ? -quantity : quantity, trimmed_string(reason_->text()));
    accept();
}

bool stock_adjustment(QWidget* owner, TradingStore& store, const std::string& number) {
    const auto selected = is_known_part(store, number) ? number : choose_part(owner, store);
    if (!selected) {
        return false;
    }

    StockAdjustment dialog(owner, store, *selected);
    return dialog.exec() == QDialog::Accepted;
}
}
