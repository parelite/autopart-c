#include "style/filter_bar.h"
#include "style/button.h"
#include "style/form_field.h"
#include "style/section.h"

#include <QGridLayout>
#include <QPushButton>

namespace autopart::app {
FilterBar::FilterBar(QVBoxLayout* layout, const QString& title)
    : section_(app::section(layout->parentWidget(), title)), filters_(new QGridLayout(section_)) {
    layout->addWidget(section_);
}

void FilterBar::add_field(const QString& caption, QWidget* control) {
    filters_->addWidget(form_field(section_, caption, control), 0, filters_->count());
}

void FilterBar::add(QWidget* control) {
    filters_->addWidget(control, 0, filters_->count(), Qt::AlignBottom);
}

void FilterBar::add_actions(std::function<void()> apply, std::function<void()> reset) {
    add(button(section_, "Apply filters", std::move(apply)));
    add(button(section_, "Reset", std::move(reset)));
}
}
