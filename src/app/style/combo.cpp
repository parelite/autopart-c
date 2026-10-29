#include "style/combo.h"

#include <QComboBox>

namespace autopart::app {
QComboBox* combo(QWidget* parent, const QStringList& choices, int selected_index) {
    auto* box = new QComboBox(parent);
    box->addItems(choices);
    box->setCurrentIndex(selected_index);
    box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    box->setMinimumContentsLength(8);
    return box;
}
}
