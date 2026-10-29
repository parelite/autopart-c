#include "style/caption_button.h"
#include "style/theme.h"

#include <QPainter>

namespace autopart::app {
namespace {
QString kind_name(CaptionButton::Kind kind) {
    switch (kind) {
    case CaptionButton::Kind::minimize:
        return "Minimize";
    case CaptionButton::Kind::maximize:
        return "Maximize";
    default:
        return "Close";
    }
}
}

CaptionButton::CaptionButton(QWidget* parent, Kind kind) : QAbstractButton(parent), kind_(kind) {
    setFixedWidth(40);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    setFocusPolicy(Qt::NoFocus);
    setAccessibleName(kind_name(kind));
}

void CaptionButton::set_hot(bool is_hot) {
    if (is_hot_ == is_hot) {
        return;
    }
    is_hot_ = is_hot;
    update();
}

void CaptionButton::set_pressed(bool is_pressed) {
    if (is_pressed_ == is_pressed) {
        return;
    }
    is_pressed_ = is_pressed;
    update();
}

void CaptionButton::enterEvent(QEnterEvent*) {
    set_hot(true);
}

void CaptionButton::leaveEvent(QEvent*) {
    set_hot(false);
    set_pressed(false);
}

QChar CaptionButton::glyph() const {
    switch (kind_) {
    case Kind::minimize:
        return QChar(0xE921);
    case Kind::maximize:
        return QChar(window()->isMaximized() ? 0xE923 : 0xE922);
    default:
        return QChar(0xE8BB);
    }
}

void CaptionButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const bool is_down = is_pressed_ || isDown();
    const bool is_highlighted = is_hot_ || is_down;

    QColor ink = theme::ink;
    if (!window()->isActiveWindow()) {
        ink.setAlphaF(0.55f);
    }

    if (is_highlighted && kind_ == Kind::close) {
        painter.fillRect(rect(), is_down ? QColor(148, 32, 22) : QColor(196, 43, 28));
        ink = Qt::white;
    } else if (is_highlighted) {
        QColor wash(Qt::white);
        wash.setAlphaF(is_down ? 0.18f : 0.10f);
        painter.fillRect(rect(), wash);
    }

    QFont font;
    font.setFamilies({"Segoe Fluent Icons", "Segoe MDL2 Assets"});
    font.setPixelSize(10);
    painter.setFont(font);
    painter.setPen(ink);
    painter.drawText(rect(), Qt::AlignCenter, QString(glyph()));
}
}
