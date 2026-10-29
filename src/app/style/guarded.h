#pragma once

#include <functional>

class QWidget;

namespace autopart::app {
std::function<void()> guarded(QWidget* owner, std::function<void()> action);
}
