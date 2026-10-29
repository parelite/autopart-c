#include "style/text_area.h"

#include <QPlainTextEdit>

namespace autopart::app {
QPlainTextEdit* text_area(QWidget* parent, const QString& value, bool read_only) {
    auto* area = new QPlainTextEdit(value, parent);
    area->setReadOnly(read_only);
    area->setTabChangesFocus(true);
    area->setMinimumHeight(56);

    if (read_only) {
        area->setFocusPolicy(Qt::ClickFocus);
    }
    return area;
}
}
