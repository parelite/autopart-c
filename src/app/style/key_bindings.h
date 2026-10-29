#pragma once

#include <functional>

class QLineEdit;
class QWidget;

namespace autopart::app {
void on_key(QWidget* owner, int key, std::function<void()> action);
void on_enter(QLineEdit* field, std::function<void()> action);
void on_key_press(QWidget* control, std::function<bool(int key)> handler);
void enter_moves_on(QLineEdit* field);
}
