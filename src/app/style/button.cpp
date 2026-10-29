#include "style/button.h"
#include "style/guarded.h"
#include "style/key_bindings.h"
#include "style/key_chip.h"
#include "style/theme.h"

#include <QPushButton>
#include <QStyleOptionButton>
#include <QStylePainter>

namespace autopart::app {
namespace {
class ActionButton : public QPushButton {
public:
    ActionButton(QWidget* parent, const QString& caption) : QPushButton(caption, parent) {}

    QSize sizeHint() const override {
        QSize size = QPushButton::sizeHint();

        if (!split_key(text()).second.isEmpty()) {
            size.rwidth() += 12;
        }
        return size;
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QStylePainter painter(this);
        QStyleOptionButton option;
        initStyleOption(&option);
        option.text.clear();
        painter.drawControl(QStyle::CE_PushButton, option);

        const auto [caption, key] = split_key(text());
        const int caption_width = fontMetrics().horizontalAdvance(caption);
        const QSize chip = key_chip_size(font(), key);
        // The 1 puts an odd spare pixel to the left of a caption without a key.
        const int content_width = key.isEmpty() ? caption_width - 1 : caption_width + 6 + chip.width();
        const int left = role() == "side-section" ? 10 : (width() - content_width) / 2;

        painter.setFont(font());
        painter.setPen(caption_color());
        painter.drawText(
            QRect(left, 0, caption_width, height()),
            Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic,
            caption
        );
        if (key.isEmpty()) {
            return;
        }

        const QPointF chip_corner(left + caption_width + 6, (height() - chip.height()) / 2.0);
        const ChipTone tone = is_on_accent() && isEnabled() ? ChipTone::dark : ChipTone::light;
        draw_key_chip(painter, QRectF(chip_corner, chip), key, tone, isEnabled());
    }

private:
    QString role() const { return property("role").toString(); }

    bool is_on_accent() const { return role() == "primary" || role() == "sales-today"; }

    QColor caption_color() const {
        if (!isEnabled()) {
            return theme::disabled_text;
        }
        if (is_on_accent()) {
            return theme::on_accent;
        }
        return role() == "danger" ? theme::part_note : theme::ink;
    }
};
}

QPushButton* button(QWidget* parent, const QString& caption, std::function<void()> action, const char* role) {
    auto* result = new ActionButton(parent, caption);
    result->setAutoDefault(false);
    result->setCursor(Qt::PointingHandCursor);

    if (role) {
        result->setProperty("role", role);
    }
    QObject::connect(result, &QPushButton::clicked, parent, guarded(parent, std::move(action)));
    return result;
}

QPushButton*
shortcut_button(QWidget* parent, const QString& caption, std::function<void()> action, const char* role) {
    const QKeySequence key(split_key(caption).second);
    on_key(parent, key[0].toCombined(), action);
    return button(parent, caption, std::move(action), role);
}
}
