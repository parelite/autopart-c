#include "style/text_conversion.h"

namespace autopart::app {
QString to_qstring(const std::string& text) {
    return QString::fromStdString(text);
}

std::string trimmed_string(const QString& text) {
    return text.trimmed().toStdString();
}
}
