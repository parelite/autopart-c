#include "point_of_sale/side_item.h"
#include "style/guarded.h"
#include "style/key_chip.h"
#include "style/theme.h"
#include "style/unavailable.h"

#include <QPainter>

namespace autopart::app {
SideItem::SideItem(QWidget* parent, const SideEntry& entry, int shortcut_digit)
    : QAbstractButton(parent), shortcut_digit_(shortcut_digit) {
    setText(entry.caption);
    setAccessibleName(entry.caption);
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setFixedHeight(22);

    if (shortcut_digit_ > 0) {
        setShortcut(QKeySequence(Qt::ALT | (Qt::Key_0 + shortcut_digit_)));
    }
    if (!entry.action) {
        mark_unavailable(this, entry.caption);
        return;
    }
    connect(this, &QAbstractButton::clicked, this, guarded(window(), entry.action));
}

void SideItem::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRect area = rect().adjusted(0, 1, 0, -1);
    paint_background(painter, area);
    paint_shortcut(painter, area);
    paint_caption(painter, area);

    if (hasFocus()) {
        painter.setPen(QPen(theme::accent, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(area).adjusted(1, 1, -1, -1), 5, 5);
    }
}

void SideItem::paint_background(QPainter& painter, const QRect& area) const {
    if (!isEnabled() || (!underMouse() && !isDown())) {
        return;
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(isDown() ? theme::selection : theme::hover);
    painter.drawRoundedRect(area, 5, 5);
}

void SideItem::paint_shortcut(QPainter& painter, const QRect& area) const {
    if (shortcut_digit_ == 0) {
        return;
    }
    const QString key = QString::number(shortcut_digit_);
    const QSize chip = key_chip_size(font(), key);
    const QPointF corner(area.left() + 4, area.center().y() - chip.height() / 2.0);
    draw_key_chip(painter, QRectF(corner, chip), key, ChipTone::light, isEnabled());
}

void SideItem::paint_caption(QPainter& painter, const QRect& area) const {
    const int left_margin = shortcut_digit_ > 0 ? 28 : 8;

    painter.setFont(font());
    painter.setPen(isEnabled() ? theme::ink : theme::disabled_text);
    painter.drawText(area.adjusted(left_margin, 0, -6, 0), Qt::AlignLeft | Qt::AlignVCenter, text());
}
}
