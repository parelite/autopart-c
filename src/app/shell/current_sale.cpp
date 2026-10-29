#include "shell/current_sale.h"
#include "point_of_sale/pos_window.h"
#include "screens.h"

namespace autopart::app {
CurrentSale::CurrentSale(QWidget* home, TradingStore& store) : home_(home), store_(store) {}

void CurrentSale::open() {
    if (!window_) {
        window_ = new PosWindow(home_, store_);
        window_->open_window();
        return;
    }

    window_->showNormal();
    window_->raise();
    window_->activateWindow();
}

void CurrentSale::recover(const std::string& kind) {
    const auto draft = choose_draft(home_, store_, kind);
    if (!draft || !leave()) {
        return;
    }

    open();
    window_->recover(*draft);
}

bool CurrentSale::leave() {
    return !window_ || window_->leave();
}

std::string CurrentSale::part() const {
    return window_ ? window_->current_part() : std::string();
}

std::string CurrentSale::customer() const {
    return window_ ? window_->customer() : std::string();
}
}
