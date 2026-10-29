#pragma once

#include <QString>

#include <exception>

class QWidget;

namespace autopart::app {
enum class Answer { yes, no, cancel };

void inform(QWidget* owner, const QString& text);
void report_error(QWidget* owner, const std::exception& error);
Answer ask(QWidget* owner, const QString& title, const QString& text);
}
