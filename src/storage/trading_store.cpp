#include "storage/trading_store.h"
#include "storage/demo/demo_seed.h"
#include "storage/schema.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <map>

namespace autopart {
namespace {
std::string branch_prefix(const std::string& branch_code) {
    std::string digits;
    std::copy_if(branch_code.begin(), branch_code.end(), std::back_inserter(digits), [](char character) {
        return character >= '0' && character <= '9';
    });
    return std::format("{:0>2}", digits);
}
}

TradingStore::TradingStore(const std::filesystem::path& path, bool seed_demo) : database_(path) {
    migrate_schema(database_);
    if (seed_demo) {
        demo::seed_demo(database_);
    }
    set_branch(
        database_.prepare("SELECT code FROM branches ORDER BY code LIMIT 1").first_text().value_or("")
    );
}

bool TradingStore::is_demo() {
    return demo::is_demo(database_);
}

std::string TradingStore::next_number(const std::string& type) {
    static const std::map<std::string, std::string> type_codes{
        {"INVOICE", "IN"},
        {"CREDIT", "CR"},
        {"QUOTE", "QT"},
        {"SUSPEND", "SU"},
        {"PURCHASE", "PO"},
        {"TRANSFER", "TR"}
    };

    database_.run("INSERT OR IGNORE INTO sequences VALUES (?,?,1)", branch_.code, type);
    const auto number =
        database_.prepare("SELECT next FROM sequences WHERE branch=? AND type=?", branch_.code, type)
            .first_integer();
    database_.run("UPDATE sequences SET next=next+1 WHERE branch=? AND type=?", branch_.code, type);

    return std::format("{}{}{:06}", branch_prefix(branch_.code), type_codes.at(type), number);
}
}
