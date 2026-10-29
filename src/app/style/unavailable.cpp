#include "style/unavailable.h"

#include <QWidget>

namespace autopart::app {
void mark_unavailable(QWidget* control, const QString& feature) {
    control->setEnabled(false);
    control->setToolTip(feature + " is not available in the local build.");
    control->setCursor(Qt::ArrowCursor);
}
}
