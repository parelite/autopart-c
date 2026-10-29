#pragma once

#include <QString>

#include <string>

class QLineEdit;
class QWidget;

namespace autopart::app {
std::string pin_hash(const std::string& code, const QString& pin);
QLineEdit* pin_input(QWidget* parent);
void require_valid_pin(const QString& pin, const QString& confirmation);
}
