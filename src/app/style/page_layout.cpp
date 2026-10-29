#include "style/page_layout.h"
#include "style/label.h"

#include <QLabel>
#include <QVBoxLayout>

namespace autopart::app {
QVBoxLayout* page_layout(QWidget* page) {
    page->setProperty("role", "page");

    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 6, 8, 6);
    layout->setSpacing(6);
    return layout;
}

void page_description(QVBoxLayout* layout, const QString& description) {
    layout->addWidget(label(layout->parentWidget(), description, "subtitle"));
}
}
