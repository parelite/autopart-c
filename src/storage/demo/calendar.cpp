#include "storage/demo/calendar.h"
#include "sales/posting_stamp.h"

#include <algorithm>
#include <format>
#include <sstream>

namespace autopart::demo {
Day opening_day() {
    return std::chrono::year{2026} / 5 / 15;
}

Day last_trading_day() {
    Day local_today;
    std::istringstream(today()) >> std::chrono::parse("%F", local_today);
    return std::max(local_today - std::chrono::days{1}, opening_day() + std::chrono::days{1});
}

std::string format_day(Day day) {
    return std::format("{:%F}", day);
}
}
