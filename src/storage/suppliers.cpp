#include "storage/database/word_search.h"
#include "storage/trading_store.h"

#include <stdexcept>

namespace autopart {
namespace {
const std::string select_suppliers =
    "SELECT code,name,address,city,postcode,telephone,email,account_reference FROM suppliers";

Supplier read_supplier(const Statement& row) {
    Supplier supplier;
    row.read_into(
        supplier.code,
        supplier.name,
        supplier.address,
        supplier.city,
        supplier.postcode,
        supplier.telephone,
        supplier.email,
        supplier.account_reference
    );
    return supplier;
}
}

std::vector<Supplier> TradingStore::suppliers(const std::string& search, int limit) {
    const WordSearch words(
        search, "code LIKE {word} OR name LIKE {word} OR city LIKE {word} OR postcode LIKE {word}", 1
    );

    auto query = database_.prepare(
        select_suppliers + " WHERE 1=1" + words.filter() + " ORDER BY code" + words.limit()
    );
    words.bind(query, limit);
    return query.read_all(read_supplier);
}

Supplier TradingStore::supplier(const std::string& code) {
    auto query = database_.prepare(select_suppliers + " WHERE code=?", code);
    query.require_row("Supplier not found. Search the supplier list or add the supplier.");
    return read_supplier(query);
}

void TradingStore::save_supplier(const Supplier& supplier) {
    if (supplier.code.empty() || supplier.name.empty() || supplier.code.size() > 12 ||
        supplier.name.size() > 160) {
        throw std::runtime_error("Enter a supplier code and name (up to 12 and 160 characters).");
    }

    database_.run(
        R"SQL(INSERT INTO suppliers VALUES (?,?,?,?,?,?,?,?) ON CONFLICT(code) DO UPDATE SET
        name=excluded.name,address=excluded.address,city=excluded.city,postcode=excluded.postcode,telephone=excluded.telephone,
        email=excluded.email,account_reference=excluded.account_reference)SQL",
        supplier.code,
        supplier.name,
        supplier.address,
        supplier.city,
        supplier.postcode,
        supplier.telephone,
        supplier.email,
        supplier.account_reference
    );
}
}
