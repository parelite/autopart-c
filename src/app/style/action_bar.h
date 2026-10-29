#pragma once

#include <QString>

#include <functional>

class QDialog;
class QHBoxLayout;
class QVBoxLayout;

namespace autopart::app {
QHBoxLayout* action_bar(QVBoxLayout* layout);
void confirm_actions(
    QVBoxLayout* layout, QDialog* dialog, const QString& caption, std::function<void()> action
);
}
