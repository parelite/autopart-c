#include "storage/database/transaction.h"

namespace autopart {
Transaction::Transaction(Database& database) : database_(database) {
    database_.execute("BEGIN IMMEDIATE");
}

Transaction::~Transaction() {
    if (is_committed_) {
        return;
    }

    try {
        database_.execute("ROLLBACK");
    } catch (...) {
    }
}

void Transaction::commit() {
    database_.execute("COMMIT");
    is_committed_ = true;
}
}
