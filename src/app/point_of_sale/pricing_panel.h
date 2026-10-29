#pragma once

#include "sales/sale.h"

#include <QObject>

#include <functional>
#include <string>
#include <vector>

class QHBoxLayout;
class QLabel;
class QTableWidget;
class QWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class PricingPanel : public QObject {
public:
    PricingPanel(
        QWidget* parent, TradingStore& store, std::function<void(const QString& price)> choose_price
    );

    void show_part(const Part& part, const std::string& customer);
    QString last_sale() const;

    QWidget* section() const { return section_; }

private:
    TradingStore& store_;
    QWidget* section_;
    std::function<void(const QString& price)> choose_price_;
    QLabel* title_ = nullptr;
    QTableWidget* prices_ = nullptr;
    QLabel* free_stock_ = nullptr;
    QLabel* location_ = nullptr;
    QLabel* list_price_ = nullptr;
    QLabel* tax_rate_ = nullptr;
    QLabel* last_sale_ = nullptr;

    void build_prices(QHBoxLayout* row);
    void build_figures(QHBoxLayout* row);
    void show_title(const Part& part);
    void show_prices(const Part& part);
    void show_last_sale(const Part& part, const std::string& customer);
    std::vector<Money> selling_prices(const Part& part) const;
    void choose_selected_price();
};
}
