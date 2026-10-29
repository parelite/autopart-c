#pragma once

#include "sales/money.h"

#include <string>
#include <vector>

namespace autopart {
struct SaleLine {
    std::string part;
    std::string description;
    std::string location;
    int quantity = 1;
    Money unit_price = 0;
    int discount_basis_points = 0;
    int tax_basis_points = 0;
    Money net = 0;
    Money tax = 0;
    int credited_quantity = 0;
    std::string reason = {};
    int source_line = 0;
};

struct Totals {
    Money goods = 0;
    Money tax = 0;
    Money total = 0;
};

int parse_quantity(const std::string& value);
SaleLine price_line(SaleLine line);
Totals total_lines(const std::vector<SaleLine>& lines);
}
