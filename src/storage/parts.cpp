#include "storage/database/transaction.h"
#include "storage/database/word_search.h"
#include "storage/trading_store.h"

#include <stdexcept>

namespace autopart {
namespace {
const std::string select_parts =
    "SELECT p.number,p.description,COALESCE(s.location,''),p.price,p.list_price,p.tax_bp,COALESCE(s.stock,0) "
    "FROM parts p LEFT JOIN branch_stock s ON s.part=p.number AND s.branch=?1";

Part read_part(const Statement& row) {
    Part part;
    row.read_into(
        part.number,
        part.description,
        part.location,
        part.price,
        part.list_price,
        part.tax_basis_points,
        part.stock
    );
    return part;
}
}

std::vector<Part> TradingStore::parts(const std::string& search, int limit) {
    const WordSearch words(search, "p.number LIKE {word} OR p.description LIKE {word}", 2);

    auto query = database_.prepare(
        select_parts + " WHERE 1=1" + words.filter() + " ORDER BY p.number" + words.limit(), branch_.code
    );
    words.bind(query, limit);
    return query.read_all(read_part);
}

Part TradingStore::part(const std::string& number) {
    auto query = database_.prepare(select_parts + " WHERE p.number=?2", branch_.code, number);
    query.require_row("Part not found. Search the product file or create the part in Database.");
    return read_part(query);
}

std::optional<std::string> TradingStore::adjacent_part(const std::string& number, int direction) {
    return database_
        .prepare(
            direction > 0 ? "SELECT number FROM parts WHERE number > ? ORDER BY number LIMIT 1"
                          : "SELECT number FROM parts WHERE number < ? ORDER BY number DESC LIMIT 1",
            number
        )
        .first_text();
}

void TradingStore::save_part(const Part& part) {
    if (part.number.empty() || part.description.empty() || part.number.size() > 32 ||
        part.description.size() > 160) {
        throw std::runtime_error("Enter a part number and description (up to 32 and 160 characters).");
    }

    price_line({.part = part.number, .unit_price = part.price, .tax_basis_points = part.tax_basis_points});
    if (part.list_price < 0 || part.list_price > 1000000000) {
        throw std::runtime_error("List price is outside the supported range.");
    }

    Transaction transaction(database_);
    database_.run(
        R"SQL(INSERT INTO parts VALUES (?,?,?,?,?) ON CONFLICT(number) DO UPDATE SET
        description=excluded.description,price=excluded.price,list_price=excluded.list_price,tax_bp=excluded.tax_bp)SQL",
        part.number,
        part.description,
        part.price,
        part.list_price,
        part.tax_basis_points
    );
    database_.run(
        R"SQL(INSERT INTO branch_stock(branch,part,location) SELECT ?,number,? FROM parts WHERE number=?
        ON CONFLICT(branch,part) DO UPDATE SET location=excluded.location)SQL",
        branch_.code,
        part.location,
        part.number
    );
    transaction.commit();
}
}
