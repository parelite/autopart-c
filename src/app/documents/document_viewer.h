#pragma once

#include "sales/sale.h"
#include "style/window.h"

class QLabel;
class QTableWidget;
class QVBoxLayout;

namespace autopart::app {
class PagePreview;

class DocumentViewer : public Window {
public:
    explicit DocumentViewer(const Document& document);

private:
    Document document_;
    int page_index_ = 0;
    QLabel* page_position_;
    QTableWidget* page_list_;
    PagePreview* preview_;

    void build_controls(QVBoxLayout* layout);
    void build_pages(QVBoxLayout* layout);
    void build_page_list(QWidget* parent);
    void build_preview(QWidget* parent);
    void build_actions(QVBoxLayout* layout);

    void show_page(int page_index);
    void print();
    void export_html();
};
}
