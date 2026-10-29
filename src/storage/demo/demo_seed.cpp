#include "storage/demo/demo_seed.h"
#include "storage/database/transaction.h"
#include "storage/demo/demo_company.h"
#include "storage/demo/reference_records.h"

namespace autopart::demo {
bool is_demo(Database& database) {
    return database.prepare("SELECT value FROM settings WHERE key='demo'").first_text() == "true";
}

void seed_demo(Database& database) {
    Transaction transaction(database);

    const bool has_records =
        database
            .prepare(
                "SELECT 1 FROM settings WHERE key='initialized' UNION ALL SELECT 1 FROM customers LIMIT 1"
            )
            .step();
    if (!has_records) {
        add_screenshot_records(database);
    }

    if (is_demo(database)) {
        add_reference_records(database);
        add_demo_company(database);
    }
    transaction.commit();
}
}
