#pragma once

#include <string>

namespace autopart {
class TradingStore;
}

namespace autopart::app {
void restore_branch(TradingStore& store, const std::string& requested);
void move_to_branch(TradingStore& store, const std::string& code);
}
