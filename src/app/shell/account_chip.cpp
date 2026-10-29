#include "shell/account_chip.h"
#include "style/text_conversion.h"
#include "style/theme.h"

#include <QPainter>
#include <QPainterPath>

namespace autopart::app {
namespace {
QString initials(const Operator& person) {
    QString letters;
    for (const auto& word : to_qstring(person.name).split(' ', Qt::SkipEmptyParts).mid(0, 2)) {
        letters += word.front().toUpper();
    }
    return letters.isEmpty() ? to_qstring(person.code).left(2) : letters;
}
}

AccountChip::AccountChip(QWidget* parent) : QAbstractButton(parent) {
    setObjectName("accountChip");
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
}

void AccountChip::show_operator(const Operator& person) {
    initials_ = initials(person);
    name_ = to_qstring(person.name);
    code_ = to_qstring(person.code);

    setAccessibleName("Signed in as " + name_ + " " + code_);
    setToolTip("Signed in as " + name_ + " (" + code_ + ")\nClick to change your PIN or log out.");
    updateGeometry();
    update();
}

QSize AccountChip::sizeHint() const {
    const int name_width = QFontMetrics(theme::bold(font())).horizontalAdvance(name_);
    const int code_width = fontMetrics().horizontalAdvance(code_);
    return {29 + name_width + 6 + code_width + 26, 26};
}

void AccountChip::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    paint_pill(painter);
    paint_avatar(painter);

    painter.setPen(Qt::white);
    const int name_right = paint_text(painter, theme::bold(font()), name_, 29);
    painter.setPen(theme::muted);
    const int code_right = paint_text(painter, font(), code_, name_right + 6);

    paint_chevron(painter, code_right + 8);
}

void AccountChip::paint_pill(QPainter& painter) const {
    const bool is_hot = underMouse() || isDown();
    const QRectF pill = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    painter.setPen(hasFocus() ? QPen(theme::accent, 1.5) : QPen(theme::border, 1));
    painter.setBrush(isDown() ? theme::selection : is_hot ? theme::hover : theme::paper);
    painter.drawRoundedRect(pill, pill.height() / 2, pill.height() / 2);
}

void AccountChip::paint_avatar(QPainter& painter) const {
    const QRectF avatar(3, (height() - 20) / 2.0, 20, 20);
    painter.setPen(Qt::NoPen);
    painter.setBrush(theme::accent);
    painter.drawEllipse(avatar);

    QFont small = theme::chip(font());
    small.setPointSizeF(small.pointSizeF() - 1);
    painter.setFont(small);
    painter.setPen(theme::on_accent);
    painter.drawText(avatar, Qt::AlignCenter, initials_);
}

int AccountChip::paint_text(QPainter& painter, const QFont& font, const QString& text, int left) const {
    const int text_width = QFontMetrics(font).horizontalAdvance(text);
    painter.setFont(font);
    painter.drawText(QRect(left, 0, text_width, height()), Qt::AlignLeft | Qt::AlignVCenter, text);
    return left + text_width;
}

void AccountChip::paint_chevron(QPainter& painter, int left) const {
    const qreal middle = height() / 2.0;
    QPainterPath chevron;
    chevron.moveTo(left, middle - 2);
    chevron.lineTo(left + 4, middle + 2);
    chevron.lineTo(left + 8, middle - 2);

    painter.setPen(QPen(theme::muted, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(chevron);
}
}
