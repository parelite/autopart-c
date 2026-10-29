#include "style/input.h"

#include <QLineEdit>

namespace autopart::app {
QLineEdit* input(QWidget* parent, const QString& value, bool read_only) {
    auto* field = new QLineEdit(value, parent);
    field->setReadOnly(read_only);
    field->setMaxLength(200);
    field->setMinimumWidth(70);
    field->setCursorPosition(0);

    if (read_only) {
        field->setFocusPolicy(Qt::ClickFocus);
    }
    return field;
}

QLineEdit* date_input(QWidget* parent) {
    auto* field = input(parent);
    field->setPlaceholderText("YYYY-MM-DD");
    return field;
}

void uppercase(QLineEdit* field) {
    QObject::connect(field, &QLineEdit::textEdited, field, [field](const QString& typed) {
        const QString capitals = typed.toUpper();
        if (capitals == typed) {
            return;
        }

        const int cursor = field->cursorPosition();
        field->setText(capitals);
        field->setCursorPosition(cursor);
    });
    field->setText(field->text().toUpper());
}

void focus_field(QLineEdit* field) {
    field->setFocus();
    field->selectAll();
}
}
