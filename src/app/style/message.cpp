#include "style/message.h"

#include <QMessageBox>

namespace autopart::app {
void inform(QWidget* owner, const QString& text) {
    QMessageBox::information(owner, "AutoPart", text);
}

void report_error(QWidget* owner, const std::exception& error) {
    QMessageBox::warning(owner, "Please check", QString::fromUtf8(error.what()));
}

Answer ask(QWidget* owner, const QString& title, const QString& text) {
    const auto choices = QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel;

    switch (QMessageBox::question(owner, title, text, choices, QMessageBox::Cancel)) {
    case QMessageBox::Yes:
        return Answer::yes;
    case QMessageBox::No:
        return Answer::no;
    default:
        return Answer::cancel;
    }
}
}
