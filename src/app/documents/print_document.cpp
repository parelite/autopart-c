#include "documents/print_document.h"
#include "documents/printed_page.h"

#include <QPainter>
#include <QPrinter>

#include <algorithm>
#include <stdexcept>

namespace autopart::app {
namespace {
QRectF fit_page(const QRectF& printable_area) {
    const qreal width =
        std::min(printable_area.width(), printable_area.height() * PrintedPage::width / PrintedPage::height);
    const qreal height = width * PrintedPage::height / PrintedPage::width;

    return QRectF((printable_area.width() - width) / 2, 0, width, height);
}
}

void print_document(const Document& document, QPrinter& printer) {
    QPainter painter;
    if (!painter.begin(&printer)) {
        throw std::runtime_error("The printer could not start this document.");
    }

    for (int page_index = 0; page_index < PrintedPage::count(document); ++page_index) {
        if (page_index > 0 && !printer.newPage()) {
            throw std::runtime_error("The printer could not start a page.");
        }

        PrintedPage page(painter, document, page_index);
        page.draw(fit_page(printer.pageRect(QPrinter::DevicePixel)));
    }

    if (!painter.end()) {
        throw std::runtime_error("The print job did not finish.");
    }
}
}
