#pragma once

#include <QRectF>
#include <QSize>
#include <QString>

#include <utility>

class QFont;
class QPainter;

namespace autopart::app {
enum class ChipTone { light, dark, solid };

QSize key_chip_size(const QFont& base, const QString& key);
void draw_key_chip(
    QPainter& painter, const QRectF& area, const QString& key, ChipTone tone, bool enabled = true
);
std::pair<QString, QString> split_key(const QString& caption);
}
