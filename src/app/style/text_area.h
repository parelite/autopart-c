#pragma once

#include <QString>

class QPlainTextEdit;
class QWidget;

namespace autopart::app {
QPlainTextEdit* text_area(QWidget* parent, const QString& value = {}, bool read_only = false);
}
