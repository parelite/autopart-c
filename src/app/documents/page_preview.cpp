#include "documents/page_preview.h"
#include "documents/printed_page.h"
#include "style/theme.h"

#include <QPainter>

namespace autopart::app {
PagePreview::PagePreview(QWidget* parent, const Document& document) : QWidget(parent), document_(document) {
    resize_to_zoom();
}

void PagePreview::show_page(int page_index) {
    page_index_ = page_index;
    update();
}

void PagePreview::set_zoom(int zoom_percent) {
    zoom_percent_ = zoom_percent;
    resize_to_zoom();
    update();
}

void PagePreview::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), theme::chrome);

    const QSizeF page_size(
        PrintedPage::width * zoom_percent_ / 100.0, PrintedPage::height * zoom_percent_ / 100.0
    );
    const QPointF page_corner((width() - page_size.width()) / 2, 16);

    PrintedPage page(painter, document_, page_index_);
    page.draw(QRectF(page_corner, page_size));
}

void PagePreview::resize_to_zoom() {
    setMinimumSize(
        PrintedPage::width * zoom_percent_ / 100 + 24, PrintedPage::height * zoom_percent_ / 100 + 32
    );
}
}
