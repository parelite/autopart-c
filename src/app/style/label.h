#pragma once

#include <QString>

class QLabel;
class QWidget;

namespace autopart::app {
QLabel* label(QWidget* parent, const QString& text, const char* role = nullptr);
}
