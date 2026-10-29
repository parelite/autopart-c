#include "storage/trading_store.h"

#include <stdexcept>

namespace autopart {
namespace {
const std::string select_branches = "SELECT code,name,address,city,postcode,state,telephone FROM branches";

Branch read_branch(const Statement& row) {
    Branch branch;
    row.read_into(
        branch.code, branch.name, branch.address, branch.city, branch.postcode, branch.state, branch.telephone
    );
    return branch;
}

Operator read_operator(const Statement& row) {
    Operator found;
    row.read_into(found.code, found.name);
    return found;
}
}

std::vector<Branch> TradingStore::branches() {
    return database_.prepare(select_branches + " ORDER BY code").read_all(read_branch);
}

std::optional<Branch> TradingStore::find_branch(const std::string& code) {
    auto query = database_.prepare(select_branches + " WHERE code=?", code);
    if (!query.step()) {
        return {};
    }
    return read_branch(query);
}

void TradingStore::set_branch(const std::string& code) {
    const auto found = find_branch(code);
    if (!found) {
        throw std::runtime_error("Branch not found. Choose one of the branches listed.");
    }
    branch_ = *found;
}

std::vector<Operator> TradingStore::operators(const std::string& search) {
    return database_
        .prepare(
            "SELECT code,name FROM operators WHERE code LIKE ?1 OR name LIKE ?1 ORDER BY code",
            "%" + search + "%"
        )
        .read_all(read_operator);
}

Operator TradingStore::find_operator(const std::string& code) {
    auto query = database_.prepare("SELECT code,name,pin_hash FROM operators WHERE code=?", code);
    query.require_row("Operator not found. Enter your operator code or search for it.");
    return {query.text(0), query.text(1), query.text(2)};
}

void TradingStore::set_operator_pin(const std::string& code, const std::string& pin_hash) {
    database_.run("UPDATE operators SET pin_hash=? WHERE code=?", pin_hash, code);
}
}
