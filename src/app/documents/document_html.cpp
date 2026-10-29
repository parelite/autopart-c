#include "documents/document_html.h"
#include "documents/document_content.h"
#include "style/text_conversion.h"

#include <ostream>

namespace autopart::app {
namespace {
constexpr auto stylesheet =
    "body{font:13px 'Segoe UI',Arial,sans-serif;color:#1b2535;margin:40px auto;max-width:820px;"
    "padding:0 32px;border-top:6px solid #2c355b}"
    "header{display:flex;justify-content:space-between;align-items:flex-start;padding:28px 0 20px;"
    "border-bottom:1px solid #c9d1dc}"
    ".brand{font-size:28px;font-weight:600}"
    ".muted{color:#4b5565}"
    ".small{font-size:11px}"
    "h1{margin:0;font-size:28px;color:#2c355b;text-align:right}"
    ".number{text-align:right;font-size:15px;margin-top:2px}"
    ".status{display:inline-block;margin-top:8px;padding:2px 10px;border-radius:10px;font-size:11px;"
    "font-weight:600}"
    ".settled{color:#14732c;background:#e3f2e7}"
    ".due{color:#8f1d1d;background:#f8e5e5}"
    ".parties{display:grid;grid-template-columns:1fr 1fr 1.2fr;gap:24px;padding:22px 0}"
    ".label{font-size:10.5px;font-weight:700;letter-spacing:.08em;text-transform:uppercase;"
    "color:#4b5565;margin-bottom:6px}"
    ".parties p{margin:0;line-height:1.5}"
    "dl{display:grid;grid-template-columns:auto 1fr;gap:3px 12px;margin:0}"
    "dt{color:#4b5565}"
    "dd{margin:0;text-align:right}"
    "table{border-collapse:collapse;width:100%;margin-top:8px}"
    "thead{display:table-header-group}"
    "tr{break-inside:avoid}"
    "th{background:#e8ecf4;font-size:10.5px;letter-spacing:.06em;text-transform:uppercase;"
    "color:#4b5565;text-align:left;padding:8px}"
    "td{padding:7px 8px;border-bottom:1px solid #e3e7ee}"
    "td:first-child{font-weight:600}"
    ".num{text-align:right;font-variant-numeric:tabular-nums}"
    ".summary{display:flex;justify-content:space-between;gap:40px;margin-top:24px}"
    ".notes{flex:1}"
    ".notes p{margin:0 0 6px;white-space:pre-wrap}"
    ".totals{width:250px}"
    ".totals div{display:flex;justify-content:space-between;padding:3px 0}"
    ".grand{border-top:1px solid #c9d1dc;margin-top:6px;padding-top:8px!important;font-size:18px;"
    "font-weight:700;color:#2c355b}"
    "footer{margin-top:48px;padding-top:10px;border-top:1px solid #c9d1dc;font-size:11px;color:#4b5565}"
    "@media print{body{margin:0;max-width:none}}";

std::string escaped(const std::string& text) {
    return to_qstring(text).toHtmlEscaped().toStdString();
}

void write_header(std::ostream& html, const Document& document) {
    html << "<header><div><div class=\"brand\">klipboard.</div>"
         << "<div class=\"muted small\">AutoPart &middot; local reference implementation</div></div>"
         << "<div><h1>" << document_title(document) << "</h1>"
         << "<div class=\"number\">" << escaped(document.number) << "</div>"
         << "<div style=\"text-align:right\"><span class=\"status "
         << (document.outstanding == 0 ? "settled" : "due") << "\">" << settlement_status(document)
         << "</span></div></div></header>";
}

void write_address(std::ostream& html, const char* caption, const Customer& customer) {
    html << "<div><div class=\"label\">" << caption << "</div>"
         << "<p><strong>" << escaped(customer.name) << "</strong><br>" << escaped(customer.address) << "<br>"
         << escaped(customer.city) << "<br>" << escaped(customer.postcode) << "</p></div>";
}

void write_parties(std::ostream& html, const Document& document) {
    html << "<section class=\"parties\">";
    write_address(html, "Bill to", document.customer);
    write_address(html, "Deliver to", document.customer);

    html << "<div><div class=\"label\">Details</div><dl>";
    for (const auto& [name, detail] : document_details(document)) {
        html << "<dt>" << name << "</dt><dd>" << escaped(detail) << "</dd>";
    }
    html << "</dl></div></section>";
}

void write_cell(std::ostream& html, const char* tag, const LineColumn& column, const std::string& text) {
    html << "<" << tag << (column.is_numeric ? " class=\"num\"" : "") << ">" << text << "</" << tag << ">";
}

void write_lines(std::ostream& html, const std::vector<SaleLine>& lines) {
    html << "<table><thead><tr>";
    for (const auto& column : line_columns) {
        write_cell(html, "th", column, column.title);
    }
    html << "</tr></thead><tbody>";

    for (const auto& line : lines) {
        const auto cells = line_cells(line);

        html << "<tr>";
        for (std::size_t column_index = 0; column_index < cells.size(); ++column_index) {
            write_cell(html, "td", line_columns[column_index], escaped(cells[column_index]));
        }
        html << "</tr>";
    }
    html << "</tbody></table>";
}

void write_payments(std::ostream& html, const std::vector<Tender>& tenders) {
    if (tenders.empty()) {
        return;
    }

    html << "<div class=\"label\">Payments</div>";
    for (const auto& tender : tenders) {
        html << "<p>" << escaped(tender.method) << " &nbsp; " << money(tender.amount);
        if (!tender.reference.empty()) {
            html << "<br><span class=\"muted small\">" << escaped(tender.reference) << "</span>";
        }
        html << "</p>";
    }
}

void write_notes(std::ostream& html, const Document& document) {
    html << "<div class=\"notes\">";
    if (!document.comments.empty()) {
        html << "<div class=\"label\">Notes</div><p>" << escaped(document.comments) << "</p>";
    }
    if (!document.source_invoice.empty()) {
        html << "<p>Credit against invoice " << escaped(document.source_invoice)
             << ". Credit posted to account; no automatic refund.</p>";
    }

    write_payments(html, document.tenders);
    html << "</div>";
}

void write_total(std::ostream& html, const char* caption, Money amount) {
    html << "<div><span class=\"muted\">" << caption << "</span><span>" << money(amount) << "</span></div>";
}

void write_totals(std::ostream& html, const Document& document) {
    html << "<div class=\"totals\">";
    write_total(html, "Goods", document.totals.goods);
    write_total(html, "Tax", document.totals.tax);
    html << "<div class=\"grand\"><span>Total (USD)</span><span>" << money(document.totals.total)
         << "</span></div>";
    write_total(html, "Outstanding", document.outstanding);
    html << "</div>";
}
}

void write_document_html(std::ostream& html, const Document& document) {
    html << "<!doctype html><html lang=\"en\"><meta charset=\"utf-8\"><title>"
         << escaped(document_title(document) + " " + document.number) << "</title><style>" << stylesheet
         << "</style>";

    write_header(html, document);
    write_parties(html, document);
    write_lines(html, document.lines);

    html << "<section class=\"summary\">";
    write_notes(html, document);
    write_totals(html, document);
    html << "</section><footer>Payment simulations do not move funds.</footer></html>";
}
}
