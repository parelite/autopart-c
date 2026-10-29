#pragma once

#include "sales/customer.h"
#include "sales/part.h"
#include "storage/database/database.h"
#include "storage/demo/dice.h"
#include "storage/demo/movement_writer.h"

#include <string>
#include <vector>

namespace autopart::demo {
struct DemoPart {
    struct Holding {
        std::string location;
        int stock = 0;
    };

    std::string number;
    std::string description;
    Money price = 0;
    int largest_purchase = 1;
    std::vector<Holding> holdings;
};

struct DemoCustomer {
    Customer record;
    Money outstanding = 0;
};

struct DemoCompany {
    Database& database;
    MovementWriter movements;
    Dice dice;
    std::vector<std::string> branch_codes;
    std::vector<DemoPart> parts;
    std::vector<DemoCustomer> customers;
};

void add_demo_company(Database& database);
void generate_parts(DemoCompany& company);
void generate_customers(DemoCompany& company);
}
