#pragma once

#include "sales/sale.h"

#include <string>

class QColor;
class QPainter;
class QRectF;

namespace autopart::app {
class PrintedPage {
public:
    static constexpr int width = 800;
    static constexpr int height = 1132;

    static int count(const Document& document);

    PrintedPage(QPainter& painter, const Document& document, int page_index);
    void draw(const QRectF& target);

private:
    struct TextStyle;

    QPainter& painter_;
    const Document& document_;
    int page_index_;

    void draw_wordmark();
    void draw_title();
    void draw_settlement();
    void draw_address(const std::string& caption, int left);
    void draw_details();
    void draw_column_titles();
    int draw_lines(int top);
    void draw_line(const SaleLine& line, int top, int row_height);
    void draw_totals(int top);
    void draw_total(const std::string& caption, Money amount, int top);
    int draw_notes(int top);
    void draw_payments(int top);
    void draw_continuation(int top);
    void draw_footer();

    void draw_caption(const std::string& caption, int left, int top);
    void draw_text(const std::string& text, const QRectF& area, const TextStyle& style);
    void draw_rule(int left, int right, int y, const QColor& colour);
};
}
