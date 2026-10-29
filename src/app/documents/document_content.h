#pragma once

#include "sales/sale.h"

#include <string>
#include <utility>
#include <vector>

namespace autopart::app {
struct LineColumn {
    const char* title;
    int printed_width;
    bool is_numeric;
};

inline constexpr LineColumn line_columns[]{
    {"Part no.", 100, false},
    {"Description", 192, false},
    {"Location", 84, false},
    {"Qty", 40, true},
    {"Price", 64, true},
    {"Disc %", 62, true},
    {"Tax %", 56, true},
    {"Amount", 90, true}
};

std::vector<std::string> line_cells(const SaleLine& line);
std::string document_title(const Document& document);
std::string settlement_status(const Document& document);
std::vector<std::pair<std::string, std::string>> document_details(const Document& document);
}
