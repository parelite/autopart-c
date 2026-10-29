#pragma once

#include <cstdint>
#include <string>

namespace autopart {
using Money = std::int64_t;

Money parse_money(const std::string& value);
std::string money(Money value);
std::string percentage(int basis_points);
}
