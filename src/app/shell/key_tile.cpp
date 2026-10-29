#include "shell/key_tile.h"
#include "shell/module.h"
#include "style/key_chip.h"
#include "style/theme.h"

#include <QPainter>

namespace autopart::app {
KeyTile::KeyTile(QWidget* parent, int key) : QAbstractButton(parent), key_(key) {
    setObjectName(QString("homeKeyF%1").arg(key));
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setContextMenuPolicy(Qt::CustomContextMenu);
    setMinimumSize(150, 60);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void KeyTile::show_module(const Module* module) {
    module_ = module;
    setText(module ? module->caption : "Not assigned");
    setAccessibleName(QString("F%1 %2").arg(key_).arg(text()));
    setToolTip(
        module ? module->description + "\nRight-click to change this key."
               : QString("Right-click to choose what F%1 opens.").arg(key_)
    );
    update();
}

void KeyTile::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    paint_card(painter);
    paint_key(painter);

    if (module_) {
        const QPixmap symbol = app::icon(module_->icon).pixmap(QSize(18, 18), devicePixelRatioF());
        painter.drawPixmap(QRect(width() - 30, 8, 18, 18), symbol);
    }

    QFont caption_font = font();
    caption_font.setWeight(QFont::DemiBold);
    painter.setPen(module_ ? QColor(Qt::white) : theme::muted);
    paint_line(painter, caption_font, text(), QRect(11, 27, width() - 22, 16));

    painter.setPen(theme::muted);
    const QString description = module_ ? module_->description : "Right-click to assign";
    paint_line(painter, font(), description, QRect(11, 42, width() - 22, 14));
}

void KeyTile::paint_card(QPainter& painter) const {
    const bool is_hot = underMouse() || isDown();
    const QColor outline = hasFocus() ? theme::accent : is_hot ? QColor(83, 79, 104) : theme::border;
    const QColor fill = isDown() ? theme::selection : is_hot ? QColor(34, 33, 44) : theme::paper;

    painter.setPen(QPen(outline, hasFocus() ? 2 : 1, module_ ? Qt::SolidLine : Qt::DashLine));
    painter.setBrush(fill);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 6, 6);
}

void KeyTile::paint_key(QPainter& painter) const {
    const QString key = QString("F%1").arg(key_);
    const QSize chip = key_chip_size(font(), key) + QSize(4, 0);
    draw_key_chip(painter, QRectF(QPointF(10, 9), chip), key, ChipTone::solid, module_ != nullptr);
}

void KeyTile::paint_line(QPainter& painter, const QFont& font, const QString& line, const QRect& area) const {
    const QString visible_line = QFontMetrics(font).elidedText(line, Qt::ElideRight, area.width());
    painter.setFont(font);
    painter.drawText(area, Qt::AlignLeft | Qt::AlignVCenter, visible_line);
}
}
