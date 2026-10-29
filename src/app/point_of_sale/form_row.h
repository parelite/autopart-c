#pragma once

class QFormLayout;
class QString;
class QWidget;

namespace autopart::app {
void form_row(QFormLayout* form, const QString& caption, QWidget* field);
}
