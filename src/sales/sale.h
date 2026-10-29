#pragma once

#include "sales/branch.h"
#include "sales/credit.h"
#include "sales/customer.h"
#include "sales/document.h"
#include "sales/order.h"
#include "sales/part.h"
#include "sales/posting_stamp.h"
#include "sales/sale_line.h"

#include <string>
#include <vector>

namespace autopart {
struct SaleDraft {
    std::string customer = "A010";
    std::string operator_code = "JTN";
    std::string order_reference;
    std::string delivery = "CPU - Customer Pick Up";
    std::string comments;
    std::vector<SaleLine> lines;
    std::string request_id;
    std::string recovered_draft;
};

struct DraftSummary {
    std::string id;
    std::string kind;
    std::string customer;
    std::string date;
    Money total = 0;
};
}
