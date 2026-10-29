#include "sales/money.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <format>
#include <stdexcept>

namespace autopart {
namespace {
bool is_digit_or_point(char character) {
    return (character >= '0' && character <= '9') || character == '.';
}
}

Money parse_money(const std::string& value) {
    const auto point = value.find('.');
    const auto whole = value.substr(0, point);
    auto fraction = point == std::string::npos ? std::string{} : value.substr(point + 1);

    if (value.size() > 14 || whole.empty() || fraction.size() > 2) {
        throw std::runtime_error("Enter an amount with up to two decimal places.");
    }
    if (!std::all_of(value.begin(), value.end(), is_digit_or_point)) {
        throw std::runtime_error("Amounts must be positive numbers.");
    }
    if (fraction.find('.') != std::string::npos) {
        throw std::runtime_error("Enter a valid amount.");
    }

    Money units = 0;
    std::from_chars(whole.data(), whole.data() + whole.size(), units);

    if (units > 10000000) {
        throw std::runtime_error("Amount must not exceed 10,000,000.00.");
    }

    fraction.resize(2, '0');
    return units * 100 + (fraction[0] - '0') * 10 + fraction[1] - '0';
}

std::string money(Money value) {
    const auto amount = std::abs(value);
    return std::format("{}{}.{:02}", value < 0 ? "-" : "", amount / 100, amount % 100);
}

std::string percentage(int basis_points) {
    return money(basis_points);
}
}
