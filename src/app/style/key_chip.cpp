#include "style/key_chip.h"
#include "style/theme.h"

#include <QFontMetrics>
#include <QPainter>
#include <QRegularExpression>

#include <algorithm>

namespace autopart::app {
namespace {
struct ChipColors {
    QColor fill;
    QColor ink;
    QColor edge;
};

ChipColors chip_colors(ChipTone tone, bool enabled) {
    if (tone == ChipTone::dark) {
        return {QColor(255, 255, 255, 46), Qt::white, {}};
    }
    if (tone == ChipTone::solid) {
        return enabled ? ChipColors{theme::accent, theme::on_accent, {}}
                       : ChipColors{theme::raised, theme::disabled_text, {}};
    }
    return enabled ? ChipColors{theme::hover, QColor(196, 192, 214), theme::border_strong}
                   : ChipColors{theme::paper, theme::disabled_text, theme::border};
}
}

QSize key_chip_size(const QFont& base, const QString& key) {
    const QFontMetrics metrics(theme::chip(base));
    return {std::max(18, metrics.horizontalAdvance(key) + 8), 16};
}

void draw_key_chip(QPainter& painter, const QRectF& area, const QString& key, ChipTone tone, bool enabled) {
    const ChipColors colors = chip_colors(tone, enabled);

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(colors.fill);
    painter.drawRoundedRect(area, 3, 3);

    if (colors.edge.isValid()) {
        painter.setPen(QPen(colors.edge, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(area.adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
    }

    painter.setFont(theme::chip(painter.font()));
    painter.setPen(colors.ink);
    painter.drawText(area, Qt::AlignCenter, key);
    painter.restore();
}

std::pair<QString, QString> split_key(const QString& caption) {
    static const QRegularExpression pattern(R"(^(.*\S) {2,}(F\d{1,2})$)");

    const auto match = pattern.match(caption);
    if (!match.hasMatch()) {
        return {caption, {}};
    }
    return {match.captured(1), match.captured(2)};
}
}
