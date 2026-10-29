#pragma once

#include <QString>

class QVBoxLayout;
class QWidget;

namespace autopart::app {
QVBoxLayout* page_layout(QWidget* page);
void page_description(QVBoxLayout* layout, const QString& description);
}
