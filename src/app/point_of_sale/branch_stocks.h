#pragma once

#include <QObject>

#include <string>

class QTableWidget;
class QWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class BranchStocks : public QObject {
public:
    BranchStocks(QWidget* parent, TradingStore& store);

    void show_part(const std::string& number);

    QWidget* section() const { return section_; }

private:
    TradingStore& store_;
    QWidget* section_;
    QTableWidget* holdings_;
};
}
