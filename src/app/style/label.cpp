#include "style/label.h"

#include <QLabel>

namespace autopart::app {
QLabel* label(QWidget* parent, const QString& text, const char* role) {
    auto* result = new QLabel(text, parent);
    result->setTextFormat(Qt::PlainText);

    if (role) {
        result->setProperty("role", role);
    }
    return result;
}
}
