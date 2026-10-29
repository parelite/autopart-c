#pragma once

#include "sales/sale.h"

#include <QWidget>

namespace autopart::app {
class PagePreview : public QWidget {
public:
    PagePreview(QWidget* parent, const Document& document);
    void show_page(int page_index);
    void set_zoom(int zoom_percent);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Document& document_;
    int page_index_ = 0;
    int zoom_percent_ = 85;

    void resize_to_zoom();
};
}
