#include "style/summary_bar.h"
#include "style/label.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>

namespace autopart::app {
QHBoxLayout* summary_bar(QVBoxLayout* layout) {
    auto* bar = new QFrame(layout->parentWidget());
    bar->setProperty("role", "summary");

    auto* figures = new QHBoxLayout(bar);
    figures->setContentsMargins(18, 14, 18, 14);
    layout->addWidget(bar);
    return figures;
}

QLabel* summary_value(QHBoxLayout* layout, const QString& caption, const QString& value, bool is_prominent) {
    auto* block = new QWidget(layout->parentWidget());
    auto* content = new QVBoxLayout(block);
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(1);

    auto* figure = label(block, value, is_prominent ? "total" : "value");
    content->addWidget(label(block, caption, "hint"));
    content->addWidget(figure);

    layout->addWidget(block, 1);
    return figure;
}
}
