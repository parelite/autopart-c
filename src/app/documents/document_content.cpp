#include "documents/document_content.h"

namespace autopart::app {
std::vector<std::string> line_cells(const SaleLine& line) {
    return {
        line.part,
        line.description,
        line.location,
        std::to_string(line.quantity),
        money(line.unit_price),
        percentage(line.discount_basis_points),
        percentage(line.tax_basis_points),
        money(line.net)
    };
}

std::string document_title(const Document& document) {
    return document.type == "CREDIT" ? "Credit Note" : "Invoice";
}

std::string settlement_status(const Document& document) {
    return document.outstanding == 0 ? "Settled" : "Balance due " + money(document.outstanding);
}

std::vector<std::pair<std::string, std::string>> document_details(const Document& document) {
    return {
        {"Date", document.date},
        {"Time", document.time},
        {"Account", document.customer.code},
        {"Operator", document.operator_code},
        {"Order no.", document.order_reference.empty() ? "-" : document.order_reference},
        {"Delivery", document.delivery}
    };
}
}
