#include "storage/database/transaction.h"
#include "storage/trading_store.h"

#include <stdexcept>

namespace autopart {
namespace {
BranchStock read_branch_stock(const Statement& row) {
    BranchStock holding;
    row.read_into(holding.branch, holding.name, holding.location, holding.stock);
    return holding;
}

Movement read_movement(const Statement& row) {
    Movement movement;
    row.read_into(
        movement.date,
        movement.type,
        movement.document,
        movement.description,
        movement.quantity,
        movement.balance
    );
    return movement;
}
}

std::vector<BranchStock> TradingStore::branch_stocks(const std::string& part) {
    return database_
        .prepare(
            R"SQL(SELECT b.code,b.name,COALESCE(s.location,''),COALESCE(s.stock,0) FROM branches b
        LEFT JOIN branch_stock s ON s.branch=b.code AND s.part=?1
        WHERE b.code=?2 OR s.part IS NOT NULL OR (SELECT COUNT(*) FROM branches)<=12 ORDER BY (b.code=?2) DESC, b.code)SQL",
            part,
            branch_.code
        )
        .read_all(read_branch_stock);
}

std::vector<Movement> TradingStore::movements(const std::string& part) {
    return database_
        .prepare(
            "SELECT date,type,document,description,quantity,balance FROM movements WHERE branch=? AND part=? "
            "ORDER BY id DESC",
            branch_.code,
            part
        )
        .read_all(read_movement);
}

void TradingStore::adjust_stock(const std::string& part_number, int change, const std::string& reason) {
    if (reason.empty()) {
        throw std::runtime_error("Enter a reason for the stock adjustment.");
    }
    if (change == 0 || change < -100000 || change > 100000) {
        throw std::runtime_error("Enter a nonzero stock adjustment of up to 100,000 units.");
    }

    Transaction transaction(database_);
    const auto adjusted = part(part_number);
    if (adjusted.stock + change < 0 || adjusted.stock + change > 100000000) {
        throw std::runtime_error("Stock adjustment would put the stock balance outside its allowed range.");
    }

    change_stock(
        {.branch = branch_.code,
         .part = adjusted.number,
         .type = "ADJ",
         .quantity = change,
         .description = reason}
    );
    transaction.commit();
}

void TradingStore::change_stock(const StockChange& change) {
    database_.run(
        "INSERT OR IGNORE INTO branch_stock(branch,part) SELECT ?,number FROM parts WHERE number=?",
        change.branch,
        change.part
    );
    database_.run(
        "UPDATE branch_stock SET stock=stock+? WHERE branch=? AND part=?",
        change.quantity,
        change.branch,
        change.part
    );
    record_movement(change);
}

void TradingStore::record_movement(const StockChange& change) {
    database_.run(
        "INSERT INTO movements(branch,part,date,type,document,quantity,balance,description) SELECT "
        "?1,p.number,?2,?3,?4,?5,COALESCE(s.stock,0),?6 FROM parts p LEFT JOIN branch_stock s ON "
        "s.part=p.number AND s.branch=?1 WHERE p.number=?7",
        change.branch,
        today(),
        change.type,
        change.document,
        change.quantity,
        change.description,
        change.part
    );
}
}
