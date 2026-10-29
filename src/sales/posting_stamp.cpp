#include "sales/posting_stamp.h"

#include <atomic>
#include <ctime>
#include <format>
#include <iomanip>
#include <random>
#include <sstream>

namespace autopart {
namespace {
std::string local_time(const char* format) {
    const auto now = std::time(nullptr);
    std::tm calendar{};
    localtime_s(&calendar, &now);

    std::ostringstream text;
    text << std::put_time(&calendar, format);
    return text.str();
}
}

std::string today() {
    return local_time("%Y-%m-%d");
}

std::string time_now() {
    return local_time("%H:%M:%S");
}

std::string request_key() {
    static std::atomic<unsigned long long> sequence{0};
    thread_local std::mt19937_64 random{std::random_device{}()};
    return std::format("{:x}-{:x}", random(), ++sequence);
}
}
