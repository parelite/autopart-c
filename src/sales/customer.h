#pragma once

#include "sales/money.h"

#include <string>

namespace autopart {
struct Customer {
    std::string code;
    std::string name;
    std::string address;
    std::string city;
    std::string postcode;
    std::string state;
    std::string sales_contact;
    std::string telephone;
    std::string accounts_contact;
    std::string email;
    std::string account_type = "CASH";
    Money credit_limit = 0;
    std::string notes;
    std::string branch;
};

struct LedgerEntry {
    std::string reference;
    std::string document;
    std::string type;
    std::string date;
    std::string order_reference;
    Money amount = 0;
    Money outstanding = 0;
    Money balance = 0;
};
}
