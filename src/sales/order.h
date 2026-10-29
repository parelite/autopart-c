#pragma once

#include "sales/money.h"

#include <string>
#include <vector>

namespace autopart {
struct Supplier {
    std::string code;
    std::string name;
    std::string address;
    std::string city;
    std::string postcode;
    std::string telephone;
    std::string email;
    std::string account_reference;
};

struct OrderLine {
    std::string part;
    std::string description;
    int quantity = 0;
    int received = 0;
    Money unit_cost = 0;
};

struct Order {
    std::string number;
    std::string kind = "SUPPLIER";
    std::string branch;
    std::string source;
    std::string source_name;
    std::string status;
    std::string reference;
    std::string customer;
    std::string operator_code;
    std::string date;
    std::string due_date;
    std::string comments;
    std::vector<OrderLine> lines;
    std::string request_id;
};

struct OrderSummary {
    std::string number;
    std::string kind;
    std::string branch;
    std::string source;
    std::string source_name;
    std::string status;
    std::string date;
    std::string due_date;
    std::string reference;
    std::string customer;
    int lines = 0;
    int outstanding = 0;
    Money value = 0;
};

struct Receipt {
    int line = 0;
    int quantity = 0;
};
}
