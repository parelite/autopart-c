#pragma once

#include <QString>

#include <string>

namespace autopart::app {
QString to_qstring(const std::string& text);
std::string trimmed_string(const QString& text);
}
