#pragma once

#include <chrono>
#include <string>

namespace autopart::demo {
using Day = std::chrono::sys_days;

Day opening_day();
Day last_trading_day();
std::string format_day(Day day);
}
