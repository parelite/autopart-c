#pragma once

#include <QString>

class QLineEdit;
class QWidget;

namespace autopart::app {
QLineEdit* input(QWidget* parent, const QString& value = {}, bool read_only = false);
QLineEdit* date_input(QWidget* parent);
void uppercase(QLineEdit* field);
void focus_field(QLineEdit* field);
}
