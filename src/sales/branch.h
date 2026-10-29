#pragma once

#include <string>

namespace autopart {
struct Branch {
    std::string code;
    std::string name;
    std::string address;
    std::string city;
    std::string postcode;
    std::string state;
    std::string telephone;
};

struct Operator {
    std::string code;
    std::string name;
    std::string pin_hash;
};
}
