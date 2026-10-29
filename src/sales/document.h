#pragma once

#include "sales/customer.h"
#include "sales/sale_line.h"

#include <string>
#include <vector>

namespace autopart {
struct Tender {
    std::string method;
    Money amount = 0;
    std::string reference;
};

struct Document {
    std::string number;
    std::string type;
    std::string date;
    std::string time;
    std::string source_invoice;
    Customer customer;
    std::string operator_code;
    std::string order_reference;
    std::string delivery;
    std::string comments;
    std::vector<SaleLine> lines;
    std::vector<Tender> tenders;
    Totals totals;
    Money outstanding = 0;
    std::string branch;
};

struct DocumentSummary {
    std::string number;
    std::string type;
    std::string customer;
    std::string date;
    std::string order_reference;
    Money total = 0;
    Money outstanding = 0;
    std::string branch;
};

struct LastSale {
    std::string date;
    std::string document;
    int quantity = 0;
    Money unit_price = 0;
};

struct CardPayment {
    std::string document;
    std::string date;
    std::string method;
    Money amount = 0;
};
}
