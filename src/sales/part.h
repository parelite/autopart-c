#pragma once

#include "sales/money.h"

#include <string>

namespace autopart {
struct Part {
    std::string number;
    std::string description;
    std::string location;
    Money price = 0;
    Money list_price = 0;
    int tax_basis_points = 0;
    int stock = 0;
};

struct BranchStock {
    std::string branch;
    std::string name;
    std::string location;
    int stock = 0;
};

struct Movement {
    std::string date;
    std::string type;
    std::string document;
    std::string description;
    int quantity = 0;
    int balance = 0;
};
}
