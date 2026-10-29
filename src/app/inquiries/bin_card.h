#pragma once

#include "inquiries/stock_summary.h"
#include "sales/sale.h"
#include "style/window.h"

#include <QStringList>

#include <memory>
#include <string>
#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class DateRange;

class BinCard : public Window {
public:
    BinCard(TradingStore& store, const std::string& part_number);

private:
    TradingStore& store_;
    std::string part_number_;
    std::vector<Movement> visible_movements_;
    QLineEdit* part_;
    QLineEdit* description_;
    QLineEdit* location_;
    std::unique_ptr<StockSummary> summary_;
    QComboBox* type_;
    DateRange* dates_;
    QCheckBox* today_only_;
    QTableWidget* movements_;
    QLabel* count_;
    QPushButton* open_movement_;

    void build_part(QVBoxLayout* layout, const std::string& part_number);
    void build_filters(QVBoxLayout* layout);
    void build_movements(QVBoxLayout* layout);
    void build_actions(QVBoxLayout* layout);

    void find_part();
    void enter_part();
    void step_part(int direction);
    void show_part(const std::string& part_number);
    bool enter_movements(int key);
    void toggle_today_only();
    void reset_filters();

    void refresh();
    void show_count();
    bool passes_filters(const Movement& movement) const;
    QStringList movement_row(const Movement& movement);

    void open_movement();
    bool is_in_order_book(const Movement& movement);
    void adjust_stock();
    void export_movements();
};
}
