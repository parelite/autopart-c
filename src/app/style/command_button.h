#pragma once

#include <QString>

#include <functional>

class QAbstractButton;
class QHBoxLayout;

namespace autopart::app {
enum class Icon;

QAbstractButton* command_button(
    QHBoxLayout* layout,
    const QString& caption,
    Icon type,
    std::function<void()> action,
    bool is_primary = false
);
}
