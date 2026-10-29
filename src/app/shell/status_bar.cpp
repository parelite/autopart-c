#include "shell/status_bar.h"
#include "style/text_conversion.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>

namespace autopart::app {
StatusBar::StatusBar(QWidget* parent, bool is_demo) : QWidget(parent), branch_(new QLabel(this)) {
    setObjectName("statusBar");
    setAttribute(Qt::WA_StyledBackground);
    setFixedHeight(22);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 0, 10, 0);
    layout->setSpacing(14);
    layout->addWidget(new QLabel(is_demo ? "Reference demo data" : "Local database", this));
    layout->addWidget(new QLabel("Card and pay-by-link payments are simulated", this));
    layout->addStretch();
    layout->addWidget(branch_);
    layout->addWidget(new QLabel(QDate::currentDate().toString("ddd d MMM yyyy"), this));
}

void StatusBar::show_branch(const Branch& branch) {
    branch_->setText(to_qstring(branch.code + " " + branch.name));
}
}
