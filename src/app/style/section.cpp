#include "style/section.h"
#include "style/theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QWidget>

namespace autopart::app {
namespace {
constexpr int header_height = 24;

// Not a QFrame: that resets its contents margins to the frame width whenever it is restyled.
class Section : public QWidget {
public:
    Section(QWidget* parent, const QString& title) : QWidget(parent), title_(title) {
        setProperty("role", "section");
        setContentsMargins(3, header_height + 3, 3, 3);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        paint_card(painter);
        paint_title(painter);
    }

private:
    QString title_;

    void paint_card(QPainter& painter) const {
        QPainterPath card;
        card.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
        painter.fillPath(card, theme::paper);

        painter.save();
        painter.setClipPath(card);
        painter.fillRect(QRectF(0, 0, width(), header_height), theme::band);
        painter.restore();

        painter.setPen(QPen(theme::border, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(card);
        painter.drawLine(QPointF(0, header_height + 0.5), QPointF(width(), header_height + 0.5));
    }

    void paint_title(QPainter& painter) const {
        painter.setFont(theme::bold(font()));
        painter.setPen(theme::ink);
        painter.drawText(
            QRect(10, 0, width() - 20, header_height),
            Qt::AlignLeft | Qt::AlignVCenter,
            painter.fontMetrics().elidedText(title_, Qt::ElideRight, width() - 24)
        );
    }
};
}

QWidget* section(QWidget* parent, const QString& title) {
    return new Section(parent, title);
}
}
