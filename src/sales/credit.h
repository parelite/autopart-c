#pragma once

#include "sales/sale_line.h"

#include <string>
#include <vector>

namespace autopart {
struct CreditReason {
    std::string code;
    std::string description;
    bool restock;
};

struct CreditSelection {
    int line = 0;
    int quantity = 0;
    std::string reason;
};

const std::vector<CreditReason>& credit_reasons();
const CreditReason& find_credit_reason(const std::string& code);
SaleLine credit_line(const SaleLine& original, const CreditSelection& selection);
}
