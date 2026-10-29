#pragma once

#include <QString>

class QWidget;

namespace autopart::app {
QWidget* form_field(QWidget* parent, const QString& caption, QWidget* control);
}
