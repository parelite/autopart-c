#pragma once

#include "style/window.h"

#include <string>

class QComboBox;
class QLineEdit;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class StockAdjustment : public Window {
public:
    StockAdjustment(QWidget* owner, TradingStore& store, const std::string& number);

private:
    TradingStore& store_;
    std::string number_;
    QComboBox* direction_;
    QLineEdit* quantity_;
    QLineEdit* reason_;

    void submit();
};
}
