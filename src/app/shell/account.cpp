#include "shell/account.h"
#include "style/input.h"
#include "style/text_conversion.h"

#include <QCryptographicHash>
#include <QLineEdit>
#include <QRegularExpressionValidator>

#include <stdexcept>

namespace autopart::app {
std::string pin_hash(const std::string& code, const QString& pin) {
    const QByteArray salted = (to_qstring(code).toUpper() + ':' + pin).toUtf8();
    return QCryptographicHash::hash(salted, QCryptographicHash::Sha256).toHex().toStdString();
}

QLineEdit* pin_input(QWidget* parent) {
    auto* field = input(parent);
    field->setObjectName("pin");
    field->setEchoMode(QLineEdit::Password);
    field->setMaxLength(8);
    field->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d*"), field));
    return field;
}

void require_valid_pin(const QString& pin, const QString& confirmation) {
    if (pin.size() < 4) {
        throw std::runtime_error("Choose a PIN of 4 to 8 digits.");
    }
    if (pin != confirmation) {
        throw std::runtime_error("The two PINs do not match. Enter the new PIN again.");
    }
}
}
