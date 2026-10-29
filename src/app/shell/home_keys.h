#pragma once

#include <QString>

namespace autopart::app {
inline constexpr int home_key_count = 10;

QString default_module(int key);
QString assigned_module(int key);
void assign_module(int key, const QString& module);
}
