#include "style/command_button.h"
#include "style/guarded.h"
#include "style/icon.h"
#include "style/key_chip.h"
#include "style/theme.h"
#include "style/unavailable.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QPainter>

#include <algorithm>

namespace autopart::app {
namespace {
class CommandButton : public QAbstractButton {
public:
    CommandButton(
        QWidget* parent, const QString& caption, const QString& key, const QIcon& icon, bool is_primary
    )
        : QAbstractButton(parent), key_(key), is_primary_(is_primary) {
        setText(caption);
        setIcon(icon);
        setAccessibleName(key.isEmpty() ? caption : caption + " " + key);
        setAttribute(Qt::WA_Hover);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::TabFocus);
        setProperty("role", "command");

        const int caption_width = fontMetrics().horizontalAdvance(caption);
        const int content_width = std::max({caption_width, key_chip_size(font(), key).width(), 40});
        setFixedSize(content_width + 16, 54);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const QRectF area = QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5);
        paint_background(painter, area);
        paint_content(painter);

        if (hasFocus()) {
            painter.setPen(QPen(theme::accent, 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(area.adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
        }
    }

private:
    QString key_;
    bool is_primary_;

    QColor background() const {
        if (!isEnabled()) {
            return Qt::transparent;
        }
        if (isDown()) {
            return is_primary_ ? QColor(61, 49, 128) : theme::selection;
        }
        if (underMouse()) {
            return is_primary_ ? QColor(51, 41, 106) : theme::hover;
        }
        return is_primary_ ? QColor(42, 35, 80) : QColor(Qt::transparent);
    }

    QColor caption_color() const {
        if (!isEnabled()) {
            return theme::disabled_text;
        }
        return is_primary_ ? theme::accent_text : theme::ink;
    }

    void paint_background(QPainter& painter, const QRectF& area) const {
        painter.setPen(is_primary_ && isEnabled() ? QPen(QColor(75, 60, 160), 1) : QPen(Qt::NoPen));
        painter.setBrush(background());
        painter.drawRoundedRect(area, 4, 4);
    }

    void paint_content(QPainter& painter) const {
        const auto mode = isEnabled() ? QIcon::Normal : QIcon::Disabled;
        const QPixmap pixmap = icon().pixmap(QSize(18, 18), devicePixelRatioF(), mode);
        painter.drawPixmap(QRect((width() - 18) / 2, 4, 18, 18), pixmap);

        painter.setFont(is_primary_ ? theme::bold(font()) : font());
        painter.setPen(caption_color());
        painter.drawText(QRect(0, 22, width(), 15), Qt::AlignHCenter | Qt::AlignVCenter, text());

        if (key_.isEmpty()) {
            return;
        }
        const QSize chip = key_chip_size(font(), key_);
        const QRectF chip_area(QPointF((width() - chip.width()) / 2.0, 37), chip);
        draw_key_chip(painter, chip_area, key_, ChipTone::light, isEnabled());
    }
};
}

QAbstractButton* command_button(
    QHBoxLayout* layout, const QString& caption, Icon type, std::function<void()> action, bool is_primary
) {
    const auto [name, key] = split_key(caption);
    auto* command = new CommandButton(layout->parentWidget(), name, key, icon(type), is_primary);
    layout->addWidget(command);

    if (!action) {
        mark_unavailable(command, name);
        return command;
    }
    QObject::connect(command, &QAbstractButton::clicked, command, guarded(command, std::move(action)));
    return command;
}
}
