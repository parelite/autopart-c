#include "style/icon.h"
#include "style/theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace autopart::app {
namespace {
constexpr int grid_width = 26;
constexpr int grid_height = 24;

void draw_quit(QPainter& painter) {
    painter.drawPolyline(QPolygonF{{12, 3}, {6, 3}, {4.5, 4.5}, {4.5, 19.5}, {6, 21}, {12, 21}});
    painter.drawLine(QPointF(10, 12), QPointF(22, 12));
    painter.drawPolyline(QPolygonF{{17.5, 7.5}, {22, 12}, {17.5, 16.5}});
}

void draw_sell(QPainter& painter) {
    painter.drawPolyline(QPolygonF{{2.5, 4}, {5.5, 4}, {8.5, 15.5}, {20, 15.5}, {22.5, 7.5}, {6.6, 7.5}});
    painter.drawEllipse(QPointF(10, 19.5), 1.4, 1.4);
    painter.drawEllipse(QPointF(18.5, 19.5), 1.4, 1.4);
}

void draw_remove(QPainter& painter) {
    painter.save();
    painter.translate(13, 11.5);
    painter.rotate(-40);
    painter.drawRoundedRect(QRectF(-9, -4.5, 18, 9), 1.5, 1.5);
    painter.drawLine(QPointF(-2, -4.5), QPointF(-2, 4.5));
    painter.restore();

    painter.drawLine(QPointF(9, 21), QPointF(22, 21));
}

void draw_search(QPainter& painter) {
    painter.drawEllipse(QRectF(4, 3, 13, 13));
    painter.drawLine(QPointF(15, 14), QPointF(21.5, 20.5));
}

void draw_document(QPainter& painter) {
    QPainterPath page;
    page.moveTo(7, 2.5);
    page.lineTo(15.5, 2.5);
    page.lineTo(20.5, 7.5);
    page.lineTo(20.5, 20);
    page.quadTo(20.5, 21.5, 19, 21.5);
    page.lineTo(7, 21.5);
    page.quadTo(5.5, 21.5, 5.5, 20);
    page.lineTo(5.5, 4);
    page.quadTo(5.5, 2.5, 7, 2.5);
    painter.drawPath(page);
    painter.drawPolyline(QPolygonF{{15.5, 2.5}, {15.5, 7.5}, {20.5, 7.5}});

    painter.drawLine(QPointF(9, 11), QPointF(17, 11));
    painter.drawLine(QPointF(9, 14.5), QPointF(17, 14.5));
    painter.drawLine(QPointF(9, 18), QPointF(13.5, 18));
}

void draw_save(QPainter& painter) {
    painter.drawPolygon(QPolygonF{{5, 3.5}, {17.5, 3.5}, {21, 7}, {21, 20.5}, {5, 20.5}});
    painter.drawPolyline(QPolygonF{{8.5, 3.5}, {8.5, 8.5}, {16, 8.5}, {16, 3.5}});
    painter.drawRect(QRectF(8.5, 13.5, 9, 7));
}

void draw_previous(QPainter& painter) {
    painter.drawPolygon(QPolygonF{{19, 5}, {9, 12}, {19, 19}});
    painter.drawLine(QPointF(6, 5), QPointF(6, 19));
}

void draw_next(QPainter& painter) {
    painter.drawPolygon(QPolygonF{{7, 5}, {17, 12}, {7, 19}});
    painter.drawLine(QPointF(20, 5), QPointF(20, 19));
}

void draw_card(QPainter& painter) {
    painter.drawRoundedRect(QRectF(2.5, 5, 21, 14), 2, 2);
    painter.drawLine(QPointF(2.5, 9.5), QPointF(23.5, 9.5));
    painter.drawLine(QPointF(6, 15), QPointF(10.5, 15));
}

void draw_cash(QPainter& painter) {
    QFont font("Segoe UI");
    font.setPixelSize(12);
    font.setWeight(QFont::DemiBold);

    painter.drawEllipse(QRectF(3.5, 2.5, 19, 19));
    painter.setFont(font);
    painter.drawText(QRectF(0, 0, grid_width, grid_height), Qt::AlignCenter, "$");
}

void draw_edit(QPainter& painter) {
    painter.drawPolyline(
        QPolygonF{{12, 4}, {5.5, 4}, {4, 5.5}, {4, 19.5}, {5.5, 21}, {19.5, 21}, {21, 19.5}, {21, 13}}
    );
    painter.drawPolygon(QPolygonF{{18.5, 2.8}, {22.2, 6.5}, {13, 15.7}, {8.5, 16.5}, {9.3, 12}});
}

void draw_stock(QPainter& painter) {
    painter.drawPolygon(QPolygonF{{13, 2.5}, {22, 7}, {22, 17}, {13, 21.5}, {4, 17}, {4, 7}});
    painter.drawPolyline(QPolygonF{{4, 7}, {13, 11.5}, {22, 7}});
    painter.drawLine(QPointF(13, 11.5), QPointF(13, 21.5));
    painter.drawLine(QPointF(8.5, 4.8), QPointF(17.5, 9.3));
}

void draw_picture(QPainter& painter) {
    painter.drawEllipse(QRectF(3.5, 2.5, 19, 19));
    painter.drawEllipse(QRectF(9, 2.5, 8, 19));
    painter.drawLine(QPointF(3.5, 12), QPointF(22.5, 12));
}

void draw_catalogue(QPainter& painter) {
    painter.drawLine(QPointF(13, 6.5), QPointF(13, 20.5));
    painter.drawPolygon(
        QPolygonF{
            {13, 6.5}, {9, 4}, {3, 4}, {3, 18}, {9, 18}, {13, 20.5}, {17, 18}, {23, 18}, {23, 4}, {17, 4}
        }
    );
}

void draw_folder(QPainter& painter) {
    painter.drawPolygon(QPolygonF{{3, 5}, {10, 5}, {12, 7.5}, {23, 7.5}, {23, 20}, {3, 20}});
}

void draw_refresh(QPainter& painter) {
    painter.drawArc(QRectF(4, 3, 18, 18), 70 * 16, 290 * 16);
    painter.drawPolyline(QPolygonF{{16, 1.5}, {17.6, 3.6}, {15.5, 6.5}});
}

void draw_account(QPainter& painter) {
    QPainterPath shoulders;
    shoulders.moveTo(4.5, 21);
    shoulders.cubicTo(4.5, 14, 21.5, 14, 21.5, 21);

    painter.drawEllipse(QRectF(8.5, 3, 9, 9));
    painter.drawPath(shoulders);
}

void draw_back(QPainter& painter) {
    painter.drawLine(QPointF(20, 12), QPointF(5, 12));
    painter.drawPolyline(QPolygonF{{10, 7}, {5, 12}, {10, 17}});
}

void draw(QPainter& painter, Icon type) {
    switch (type) {
    case Icon::quit:
        return draw_quit(painter);
    case Icon::sell:
        return draw_sell(painter);
    case Icon::remove:
        return draw_remove(painter);
    case Icon::search:
        return draw_search(painter);
    case Icon::document:
        return draw_document(painter);
    case Icon::save:
        return draw_save(painter);
    case Icon::previous:
        return draw_previous(painter);
    case Icon::next:
        return draw_next(painter);
    case Icon::card:
        return draw_card(painter);
    case Icon::cash:
        return draw_cash(painter);
    case Icon::edit:
        return draw_edit(painter);
    case Icon::stock:
        return draw_stock(painter);
    case Icon::picture:
        return draw_picture(painter);
    case Icon::catalogue:
        return draw_catalogue(painter);
    case Icon::folder:
        return draw_folder(painter);
    case Icon::refresh:
        return draw_refresh(painter);
    case Icon::account:
        return draw_account(painter);
    case Icon::back:
        return draw_back(painter);
    }
}

QPixmap render(Icon type, const QColor& color) {
    constexpr int scale = 3;
    QPixmap pixmap(grid_width * scale, grid_height * scale);
    pixmap.setDevicePixelRatio(scale);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    draw(painter, type);
    return pixmap;
}
}

QIcon icon(Icon type) {
    QIcon result;
    result.addPixmap(render(type, QColor(212, 208, 228)), QIcon::Normal);
    result.addPixmap(render(type, theme::disabled_text), QIcon::Disabled);
    return result;
}
}
