#include "documents/printed_page.h"
#include "documents/document_content.h"
#include "style/text_conversion.h"
#include "style/theme.h"

#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>

namespace autopart::app {
namespace {
constexpr int lines_per_page = 15;
constexpr int page_left = 56;
constexpr int page_right = 744;
constexpr int content_width = page_right - page_left;
constexpr int table_top = 318;
constexpr int table_header_height = 30;
constexpr int notes_width = 390;

constexpr int align_left = Qt::AlignLeft | Qt::AlignVCenter;
constexpr int align_right = Qt::AlignRight | Qt::AlignVCenter;
constexpr int align_paragraph = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap;

QFont page_font(int pixel_size, QFont::Weight weight = QFont::Normal, qreal letter_spacing = 0) {
    QFont font("Segoe UI");
    font.setPixelSize(pixel_size);
    font.setWeight(weight);

    if (letter_spacing > 0) {
        font.setLetterSpacing(QFont::AbsoluteSpacing, letter_spacing);
    }
    return font;
}
}

struct PrintedPage::TextStyle {
    QFont font = page_font(13);
    QColor colour = theme::print::ink;
    int alignment = align_left;
};

int PrintedPage::count(const Document& document) {
    const int line_count = static_cast<int>(document.lines.size());
    return std::max(1, (line_count + lines_per_page - 1) / lines_per_page);
}

PrintedPage::PrintedPage(QPainter& painter, const Document& document, int page_index)
    : painter_(painter), document_(document), page_index_(page_index) {}

void PrintedPage::draw(const QRectF& target) {
    painter_.save();
    painter_.translate(target.topLeft());
    painter_.scale(target.width() / width, target.height() / height);
    painter_.setRenderHint(QPainter::Antialiasing);
    painter_.setRenderHint(QPainter::TextAntialiasing);

    painter_.fillRect(QRectF(0, 0, width, height), Qt::white);
    painter_.fillRect(QRectF(0, 0, width, 6), theme::print::brand);

    draw_wordmark();
    draw_title();
    draw_settlement();
    draw_rule(page_left, page_right, 138, theme::print::border);

    draw_address("BILL TO", page_left);
    draw_address("DELIVER TO", page_left + 224);
    draw_details();

    draw_column_titles();
    const int lines_bottom = draw_lines(table_top + table_header_height);

    if (page_index_ == count(document_) - 1) {
        const int summary_top = lines_bottom + 32;
        draw_totals(summary_top);
        draw_payments(draw_notes(summary_top));
    } else {
        draw_continuation(lines_bottom + 10);
    }

    draw_footer();
    painter_.restore();
}

void PrintedPage::draw_wordmark() {
    draw_text("klipboard.", QRectF(page_left, 34, 300, 40), {.font = page_font(30, QFont::DemiBold)});
    draw_text(
        "AutoPart \xC2\xB7 local reference implementation",
        QRectF(page_left, 76, 340, 18),
        {.font = page_font(11), .colour = theme::print::muted}
    );
}

void PrintedPage::draw_title() {
    const int left = page_right - 340;

    draw_text(
        document_title(document_),
        QRectF(left, 32, 340, 40),
        {.font = page_font(30, QFont::Bold), .colour = theme::print::brand, .alignment = align_right}
    );
    draw_text(document_.number, QRectF(left, 72, 340, 22), {.font = page_font(15), .alignment = align_right});
}

void PrintedPage::draw_settlement() {
    const bool is_settled = document_.outstanding == 0;
    const std::string status = settlement_status(document_);
    const QFont font = page_font(11, QFont::DemiBold);

    const qreal pill_width = QFontMetricsF(font).horizontalAdvance(to_qstring(status)) + 22;
    const QRectF pill(page_right - pill_width, 100, pill_width, 20);

    painter_.setPen(Qt::NoPen);
    painter_.setBrush(is_settled ? QColor(227, 242, 231) : QColor(248, 229, 229));
    painter_.drawRoundedRect(pill, 10, 10);

    draw_text(
        status,
        pill,
        {.font = font,
         .colour = is_settled ? theme::print::settled : theme::print::due,
         .alignment = Qt::AlignCenter}
    );
}

void PrintedPage::draw_address(const std::string& caption, int left) {
    const Customer& customer = document_.customer;
    const std::string address = customer.address + "\n" + customer.city + "\n" + customer.postcode;

    draw_caption(caption, left, 160);
    draw_text(customer.name, QRectF(left, 182, 200, 20), {.font = page_font(13, QFont::DemiBold)});
    draw_text(address, QRectF(left, 202, 200, 66), {.alignment = align_paragraph});
}

void PrintedPage::draw_details() {
    const int left = page_right - 236;
    int top = 182;

    draw_caption("DETAILS", left, 160);

    for (const auto& [name, detail] : document_details(document_)) {
        draw_text(name, QRectF(left, top, 72, 20), {.colour = theme::print::muted});
        draw_text(detail, QRectF(left + 72, top, 164, 20), {.alignment = align_right});
        top += 20;
    }
}

void PrintedPage::draw_column_titles() {
    painter_.fillRect(QRectF(page_left, table_top, content_width, table_header_height), theme::print::band);

    int left = page_left;
    for (const auto& column : line_columns) {
        draw_text(
            QString(column.title).toUpper().toStdString(),
            QRectF(left + 8, table_top, column.printed_width - 16, table_header_height),
            {.font = page_font(11, QFont::Bold, 0.4),
             .colour = theme::print::muted,
             .alignment = column.is_numeric ? align_right : align_left}
        );
        left += column.printed_width;
    }
}

int PrintedPage::draw_lines(int top) {
    constexpr int row_height = 28;
    const QColor row_rule(227, 231, 238);

    if (document_.lines.empty()) {
        draw_text(
            "No lines on this document.",
            QRectF(page_left + 8, top, content_width, row_height),
            {.colour = theme::print::muted}
        );
        draw_rule(page_left, page_right, top + row_height, row_rule);
        return top + row_height;
    }

    const int first_line = page_index_ * lines_per_page;
    const int end_line = std::min(first_line + lines_per_page, static_cast<int>(document_.lines.size()));

    for (int line_index = first_line; line_index < end_line; ++line_index) {
        draw_line(document_.lines[line_index], top, row_height);
        top += row_height;
        draw_rule(page_left, page_right, top, row_rule);
    }
    return top;
}

void PrintedPage::draw_line(const SaleLine& line, int top, int row_height) {
    const auto cells = line_cells(line);
    int left = page_left;

    for (std::size_t column_index = 0; column_index < cells.size(); ++column_index) {
        const auto& column = line_columns[column_index];

        draw_text(
            cells[column_index],
            QRectF(left + 8, top, column.printed_width - 16, row_height),
            {.font = page_font(13, column_index == 0 ? QFont::DemiBold : QFont::Normal),
             .alignment = column.is_numeric ? align_right : align_left}
        );
        left += column.printed_width;
    }
}

void PrintedPage::draw_totals(int top) {
    const int left = page_right - 250;
    const QFont total_font = page_font(18, QFont::Bold);

    draw_total("Goods", document_.totals.goods, top);
    draw_total("Tax", document_.totals.tax, top + 22);
    draw_rule(left, page_right, top + 50, theme::print::border);

    draw_text(
        "Total (USD)", QRectF(left, top + 56, 130, 34), {.font = total_font, .colour = theme::print::brand}
    );
    draw_text(
        money(document_.totals.total),
        QRectF(left + 110, top + 56, 140, 34),
        {.font = total_font, .colour = theme::print::brand, .alignment = align_right}
    );

    draw_total("Outstanding", document_.outstanding, top + 94);
}

void PrintedPage::draw_total(const std::string& caption, Money amount, int top) {
    const int left = page_right - 250;

    draw_text(caption, QRectF(left, top, 130, 22), {.colour = theme::print::muted});
    draw_text(money(amount), QRectF(left + 130, top, 120, 22), {.alignment = align_right});
}

int PrintedPage::draw_notes(int top) {
    std::string notes = document_.comments;

    if (!document_.source_invoice.empty()) {
        notes += notes.empty() ? "" : "\n";
        notes += "Credit against invoice " + document_.source_invoice + ". No automatic refund.";
    }
    if (notes.empty()) {
        return top;
    }

    draw_caption("NOTES", page_left, top);
    draw_text(notes, QRectF(page_left, top + 22, notes_width, 72), {.alignment = align_paragraph});
    return top + 108;
}

void PrintedPage::draw_payments(int top) {
    if (document_.tenders.empty()) {
        return;
    }

    draw_caption("PAYMENTS", page_left, top);
    top += 22;

    for (const auto& tender : document_.tenders) {
        const bool reaches_footer = top > 1036;
        if (reaches_footer) {
            return;
        }

        draw_text(tender.method, QRectF(page_left, top, 160, 20), {});
        draw_text(money(tender.amount), QRectF(page_left + 160, top, 90, 20), {.alignment = align_right});
        top += 20;
    }
}

void PrintedPage::draw_continuation(int top) {
    draw_text(
        "Continued on page " + std::to_string(page_index_ + 2),
        QRectF(page_left, top, content_width, 20),
        {.font = page_font(11), .colour = theme::print::muted, .alignment = align_right}
    );
}

void PrintedPage::draw_footer() {
    const std::string page_number =
        "Page " + std::to_string(page_index_ + 1) + " of " + std::to_string(count(document_));

    draw_rule(page_left, page_right, 1066, theme::print::border);
    draw_text(
        "Payment simulations do not move funds.",
        QRectF(page_left, 1074, 400, 20),
        {.font = page_font(11), .colour = theme::print::muted}
    );
    draw_text(
        document_title(document_) + " " + document_.number + "  \xC2\xB7  " + page_number,
        QRectF(page_right - 300, 1074, 300, 20),
        {.font = page_font(11), .colour = theme::print::muted, .alignment = align_right}
    );
}

void PrintedPage::draw_caption(const std::string& caption, int left, int top) {
    draw_text(
        caption,
        QRectF(left, top, 200, 16),
        {.font = page_font(11, QFont::Bold, 0.9), .colour = theme::print::muted}
    );
}

void PrintedPage::draw_text(const std::string& text, const QRectF& area, const TextStyle& style) {
    painter_.setFont(style.font);
    painter_.setPen(style.colour);

    QString shown_text = to_qstring(text);
    if (!(style.alignment & Qt::TextWordWrap)) {
        shown_text = painter_.fontMetrics().elidedText(shown_text, Qt::ElideRight, qRound(area.width()));
    }
    painter_.drawText(area, style.alignment, shown_text);
}

void PrintedPage::draw_rule(int left, int right, int y, const QColor& colour) {
    painter_.setPen(QPen(colour, 1));
    painter_.drawLine(QPointF(left, y), QPointF(right, y));
}
}
