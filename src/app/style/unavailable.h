#pragma once

#include <QString>

class QWidget;

namespace autopart::app {
void mark_unavailable(QWidget* control, const QString& feature);
}
