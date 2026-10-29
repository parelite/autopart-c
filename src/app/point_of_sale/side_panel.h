#pragma once

#include "point_of_sale/side_item.h"

#include <QWidget>

#include <functional>
#include <vector>

class QVBoxLayout;

namespace autopart::app {
class SidePanel : public QWidget {
public:
    explicit SidePanel(QWidget* parent);

    void add_section(const QString& title, bool is_open, std::function<void()> toggle);
    void add_numbered_entries(const std::vector<SideEntry>& entries);
    void add_footer(std::function<void()> sales_today, const std::vector<SideEntry>& entries);

private:
    QVBoxLayout* layout_;
};
}
