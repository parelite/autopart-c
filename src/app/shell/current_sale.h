#pragma once

#include <QPointer>

#include <string>

class QWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class PosWindow;

class CurrentSale {
public:
    CurrentSale(QWidget* home, TradingStore& store);

    void open();
    void recover(const std::string& kind);
    bool leave();

    std::string part() const;
    std::string customer() const;

private:
    QWidget* home_;
    TradingStore& store_;
    QPointer<PosWindow> window_;
};
}
