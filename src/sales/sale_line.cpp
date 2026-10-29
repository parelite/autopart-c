#include "sales/sale_line.h"

#include <charconv>
#include <stdexcept>

namespace autopart {
int parse_quantity(const std::string& value) {
    const auto* end = value.data() + value.size();
    int quantity = 0;
    const auto parsed = std::from_chars(value.data(), end, quantity);

    if (parsed.ec != std::errc{} || parsed.ptr != end || quantity < 1 || quantity > 100000) {
        throw std::runtime_error("Quantity must be a whole number between 1 and 100,000.");
    }
    return quantity;
}

SaleLine price_line(SaleLine line) {
    if (line.quantity < 1 || line.quantity > 100000) {
        throw std::runtime_error("Quantity is outside the supported range.");
    }
    if (line.unit_price < 0 || line.unit_price > 1000000000) {
        throw std::runtime_error("Unit price is outside the supported range.");
    }
    if (line.discount_basis_points < 0 || line.discount_basis_points > 10000) {
        throw std::runtime_error("Discount must be between 0 and 100 percent.");
    }
    if (line.tax_basis_points < 0 || line.tax_basis_points > 10000) {
        throw std::runtime_error("Tax rate must be between 0 and 100 percent.");
    }

    // Tax is rounded per line, never on the document total; halves round away from zero.
    line.net = (line.unit_price * line.quantity * (10000 - line.discount_basis_points) + 5000) / 10000;
    line.tax = (line.net * line.tax_basis_points + 5000) / 10000;
    return line;
}

Totals total_lines(const std::vector<SaleLine>& lines) {
    if (lines.size() > 200) {
        throw std::runtime_error("A document can contain up to 200 lines.");
    }

    Totals totals;
    for (const auto& line : lines) {
        const auto priced = price_line(line);
        totals.goods += priced.net;
        totals.tax += priced.tax;
    }

    totals.total = totals.goods + totals.tax;
    return totals;
}
}
