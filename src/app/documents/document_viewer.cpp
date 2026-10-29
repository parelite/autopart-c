#include "documents/document_viewer.h"
#include "documents/document_html.h"
#include "documents/page_preview.h"
#include "documents/print_document.h"
#include "documents/printed_page.h"
#include "screens.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/combo.h"
#include "style/data_table.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace autopart::app {
DocumentViewer::DocumentViewer(const Document& document)
    : Window(home, "Document preview", 1180, 820), document_(document) {
    setObjectName("documentPreview");

    auto* layout = page_layout(body());
    page_description(layout, to_qstring(document_.number + "  |  " + document_.customer.name));
    build_controls(layout);
    build_pages(layout);
    build_actions(layout);

    show_page(0);
}

void DocumentViewer::build_controls(QVBoxLayout* layout) {
    auto* page = body();
    auto* controls = new QHBoxLayout;
    layout->addLayout(controls);

    auto* zoom = combo(page, {"75%", "85%", "100%"}, 1);
    zoom->setAccessibleName("Preview zoom");
    connect(zoom, &QComboBox::currentTextChanged, this, [this](const QString& percentage) {
        preview_->set_zoom(percentage.chopped(1).toInt());
    });
    page_position_ = label(page, "", "hint");

    controls->addWidget(label(page, "Zoom", "field-label"));
    controls->addWidget(zoom);
    controls->addWidget(button(page, "Previous page", [this] { show_page(page_index_ - 1); }));
    controls->addWidget(button(page, "Next page", [this] { show_page(page_index_ + 1); }));
    controls->addStretch();
    controls->addWidget(page_position_);
}

void DocumentViewer::build_pages(QVBoxLayout* layout) {
    auto* split = new QSplitter(body());
    build_page_list(split);
    build_preview(split);

    split->setStretchFactor(1, 1);
    layout->addWidget(split, 1);
}

void DocumentViewer::build_page_list(QWidget* parent) {
    page_list_ = data_table(parent, {{"Pages", 120}});
    page_list_->setMaximumWidth(170);
    page_list_->horizontalHeader()->hide();

    std::vector<QStringList> page_names;
    for (int page_number = 1; page_number <= PrintedPage::count(document_); ++page_number) {
        page_names.push_back({QString("Page %1").arg(page_number)});
    }
    set_rows(page_list_, page_names);
    select_row(page_list_, 0);

    connect(page_list_, &QTableWidget::currentCellChanged, this, [this](int row) {
        if (row >= 0) {
            show_page(row);
        }
    });
}

void DocumentViewer::build_preview(QWidget* parent) {
    auto* scroller = new QScrollArea(parent);
    scroller->setAlignment(Qt::AlignHCenter);
    scroller->setStyleSheet("QScrollArea{background:#0e0d13;border:1px solid #2b2936;border-radius:6px;}");

    preview_ = new PagePreview(scroller, document_);
    scroller->setWidget(preview_);
    scroller->setWidgetResizable(true);
}

void DocumentViewer::build_actions(QVBoxLayout* layout) {
    auto* page = body();
    auto* actions = action_bar(layout);

    actions->addWidget(button(page, "Close", [this] { reject(); }));
    actions->addStretch();
    actions->addWidget(shortcut_button(page, "Export HTML  F3", [this] { export_html(); }));
    actions->addWidget(shortcut_button(page, "Print  F2", [this] { print(); }, "primary"));
}

void DocumentViewer::show_page(int page_index) {
    const int page_count = PrintedPage::count(document_);

    page_index_ = std::clamp(page_index, 0, page_count - 1);
    preview_->show_page(page_index_);
    page_position_->setText(QString("Page %1 of %2").arg(page_index_ + 1).arg(page_count));

    if (selected_row(page_list_) != page_index_) {
        select_row(page_list_, page_index_);
    }
}

void DocumentViewer::print() {
    QPrinter printer(QPrinter::HighResolution);
    printer.setDocName(to_qstring(document_.number));

    QPrintDialog dialog(&printer, this);
    if (dialog.exec() == QDialog::Accepted) {
        print_document(document_, printer);
    }
}

void DocumentViewer::export_html() {
    const auto path = QFileDialog::getSaveFileName(
        this, "Export invoice", to_qstring(document_.number + ".html"), "HTML documents (*.html)"
    );
    if (path.isEmpty()) {
        return;
    }

    std::ofstream file{std::filesystem::path(path.toStdWString())};
    if (!file) {
        throw std::runtime_error("Cannot write to the selected file.");
    }

    write_document_html(file, document_);
    file.close();
    if (!file) {
        throw std::runtime_error("The invoice export could not be completed.");
    }

    inform(this, "Invoice exported. Open the HTML file in a browser to view or print it.");
}

void invoice_viewer(QWidget*, const Document& document) {
    (new DocumentViewer(document))->open_window();
}
}
