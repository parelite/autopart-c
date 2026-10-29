#pragma once

#include <QString>

#include <functional>

class QPushButton;
class QWidget;

namespace autopart::app {
QPushButton*
button(QWidget* parent, const QString& caption, std::function<void()> action, const char* role = nullptr);
// Binds the key that ends the caption ("Post payment  F2"). It works while the button is disabled.
QPushButton* shortcut_button(
    QWidget* parent, const QString& caption, std::function<void()> action, const char* role = nullptr
);
}
