#pragma once

#include <QString>

class QHBoxLayout;
class QLabel;
class QVBoxLayout;

namespace autopart::app {
QHBoxLayout* summary_bar(QVBoxLayout* layout);
QLabel* summary_value(
    QHBoxLayout* layout, const QString& caption, const QString& value = {}, bool is_prominent = false
);
}
