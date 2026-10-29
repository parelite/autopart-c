#pragma once

#include <QStringList>

class QComboBox;
class QWidget;

namespace autopart::app {
QComboBox* combo(QWidget* parent, const QStringList& choices, int selected_index = 0);
}
