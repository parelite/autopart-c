#pragma once

#include <QWidget>

#include <string>
#include <vector>

class QHBoxLayout;
class QTableWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class RecentDocuments : public QWidget {
public:
    RecentDocuments(QWidget* parent, TradingStore& store);

    void refresh();

private:
    TradingStore& store_;
    QTableWidget* table_;
    std::vector<std::string> numbers_;

    QTableWidget* build_table();
    QHBoxLayout* build_heading();
    void open_selected();
};
}
