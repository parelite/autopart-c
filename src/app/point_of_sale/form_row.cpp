#include "point_of_sale/form_row.h"
#include "style/label.h"

#include <QFormLayout>
#include <QLabel>

namespace autopart::app {
void form_row(QFormLayout* form, const QString& caption, QWidget* field) {
    auto* caption_label = label(form->parentWidget(), caption, "form-label");
    caption_label->setBuddy(field);
    form->addRow(caption_label, field);
}
}
