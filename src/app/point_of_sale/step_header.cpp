#include "point_of_sale/step_header.h"
#include "style/guarded.h"
#include "style/label.h"

#include <QFrame>
#include <QLabel>
#include <QSignalBlocker>
#include <QTabBar>
#include <QVBoxLayout>

#include <utility>

namespace autopart::app {
StepHeader::StepHeader(
    QWidget* parent, int step_index, const QString& sale_state, std::function<void(int)> choose_step
)
    : QWidget(parent),
      step_index_(step_index),
      choose_step_(std::move(choose_step)),
      tabs_(new QTabBar(this)) {
    tabs_->setObjectName("saleTabs");
    tabs_->setDrawBase(false);
    tabs_->setExpanding(false);
    for (const auto* title : {"&Customer Detail", "&Product Details", "End of &Transaction", "Inquiri&es"}) {
        tabs_->addTab(title);
    }
    tabs_->setCurrentIndex(step_index_);
    connect(tabs_, &QTabBar::currentChanged, this, guarded(window(), [this] { request_step(); }));

    auto* state = label(this, sale_state, "status-pill");
    state->setObjectName("saleState");

    auto* row = new QHBoxLayout;
    row->setSpacing(12);
    row->addWidget(tabs_);
    row->addStretch();
    row->addWidget(state);

    auto* rule = new QFrame(this);
    rule->setProperty("role", "rule");
    rule->setFixedHeight(1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(row);
    layout->addWidget(rule);
}

void StepHeader::request_step() {
    const int requested_index = tabs_->currentIndex();

    // Leaving a step can be refused, so the tab only moves when the window rebuilds on the new one.
    const QSignalBlocker blocker(tabs_);
    tabs_->setCurrentIndex(step_index_);
    choose_step_(requested_index);
}
}
