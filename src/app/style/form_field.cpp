#include "style/form_field.h"
#include "style/label.h"

#include <QLabel>
#include <QVBoxLayout>

namespace autopart::app {
QWidget* form_field(QWidget* parent, const QString& caption, QWidget* control) {
    auto* field = new QWidget(parent);
    auto* layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);

    auto* caption_label = label(field, caption, "field-label");
    caption_label->setBuddy(control);
    control->setAccessibleName(caption);

    layout->addWidget(caption_label);
    layout->addWidget(control);
    return field;
}
}
