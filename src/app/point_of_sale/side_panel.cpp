#include "point_of_sale/side_panel.h"
#include "style/button.h"

#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

namespace autopart::app {
SidePanel::SidePanel(QWidget* parent) : QWidget(parent), layout_(new QVBoxLayout(this)) {
    setFixedWidth(200);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(1);
}

void SidePanel::add_section(const QString& title, bool is_open, std::function<void()> toggle) {
    const QChar arrow = is_open ? QChar(0x25BE) : QChar(0x25B8);

    if (!layout_->isEmpty()) {
        layout_->addSpacing(4);
    }
    layout_->addWidget(button(this, QString(arrow) + "   " + title, std::move(toggle), "side-section"));
}

void SidePanel::add_numbered_entries(const std::vector<SideEntry>& entries) {
    int shortcut_digit = 1;
    for (const auto& entry : entries) {
        layout_->addWidget(new SideItem(this, entry, shortcut_digit++));
    }
}

void SidePanel::add_footer(std::function<void()> sales_today, const std::vector<SideEntry>& entries) {
    layout_->addSpacing(14);
    layout_->addWidget(button(this, "Sales Today", std::move(sales_today), "sales-today"));
    layout_->addSpacing(2);

    for (const auto& entry : entries) {
        layout_->addWidget(new SideItem(this, entry));
    }
    layout_->addStretch();
}
}
