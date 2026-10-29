#pragma once

#include "sales/sale.h"
#include "style/window.h"

class QLineEdit;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class ChangePinWindow : public Window {
public:
    ChangePinWindow(QWidget* owner, TradingStore& store, const Operator& person);

private:
    TradingStore& store_;
    std::string operator_code_;
    QLineEdit* current_pin_;
    QLineEdit* new_pin_;
    QLineEdit* confirmation_;

    void submit();
};
}
