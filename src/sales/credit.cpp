#include "sales/credit.h"

#include <algorithm>
#include <stdexcept>

namespace autopart {
namespace {
// Credits take the difference between running totals, so partial credits sum exactly to the original line.
Money credit_amount(Money line_amount, const SaleLine& original, int quantity) {
    const auto share = [&](int credited_quantity) {
        return (line_amount * credited_quantity + original.quantity / 2) / original.quantity;
    };
    return share(original.credited_quantity) - share(original.credited_quantity + quantity);
}
}

const std::vector<CreditReason>& credit_reasons() {
    static const std::vector<CreditReason> reasons{
        {"CR1", "WRONG PART", true},
        {"CR2", "PART NOT REQUIRED", true},
        {"CR4", "FAULTY PART", false},
        {"CR5", "SPECIAL ORDER PART", true},
        {"CR9", "BOOKED OUT IN ERROR", true}
    };
    return reasons;
}

const CreditReason& find_credit_reason(const std::string& code) {
    const auto& reasons = credit_reasons();
    const auto reason = std::find_if(reasons.begin(), reasons.end(), [&](const CreditReason& candidate) {
        return candidate.code == code;
    });

    if (reason == reasons.end()) {
        throw std::runtime_error("Select a supported credit reason.");
    }
    return *reason;
}

SaleLine credit_line(const SaleLine& original, const CreditSelection& selection) {
    if (selection.quantity < 1 || selection.quantity > original.quantity - original.credited_quantity) {
        throw std::runtime_error(
            "Credit quantity exceeds the uncredited quantity for " + original.part + "."
        );
    }

    auto line = original;
    line.net = credit_amount(original.net, original, selection.quantity);
    line.tax = credit_amount(original.tax, original, selection.quantity);
    line.quantity = selection.quantity;
    line.reason = find_credit_reason(selection.reason).code;
    line.source_line = selection.line;
    return line;
}
}
