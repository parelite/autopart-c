#include "storage/demo/demo_company.h"
#include "storage/demo/calendar.h"
#include "storage/demo/trading_season.h"

#include <format>

namespace autopart::demo {
namespace {
std::string read_code(const Statement& row) {
    return row.text(0);
}

void add_closing_stock(DemoCompany& company) {
    auto insert_stock = company.database.prepare("INSERT OR IGNORE INTO branch_stock VALUES (?,?,?,?)");
    const auto order_date = format_day(last_trading_day());
    int order_number = 308631;

    for (const auto& part : company.parts) {
        for (std::size_t branch_index = 0; branch_index < part.holdings.size(); ++branch_index) {
            const auto& holding = part.holdings[branch_index];
            const auto& branch_code = company.branch_codes[branch_index];
            if (holding.location.empty()) {
                continue;
            }

            insert_stock.bind_all(branch_code, part.number, holding.location, holding.stock).execute();
            if (holding.stock >= 5 || !company.dice.chance(30)) {
                continue;
            }
            company.movements.write(
                branch_code,
                part.number,
                {.date = order_date,
                 .type = "PORD",
                 .document = std::format("PO{:06}", order_number++),
                 .description = "Supplier order - on order",
                 .quantity = company.dice.between(2, 24),
                 .balance = holding.stock}
            );
        }
    }
}

void raise_exceeded_credit_limits(DemoCompany& company) {
    for (const auto& customer : company.customers) {
        if (customer.outstanding <= customer.record.credit_limit) {
            continue;
        }
        company.database.run(
            "UPDATE customers SET credit_limit=? WHERE code=?",
            (customer.outstanding / 50000 + 2) * 50000,
            customer.record.code
        );
    }
}
}

void add_demo_company(Database& database) {
    if (database.prepare("SELECT 1 FROM settings WHERE key='demo_scale'").step()) {
        return;
    }

    DemoCompany company{
        .database = database,
        .movements = MovementWriter(database),
        .branch_codes = database.prepare("SELECT code FROM branches ORDER BY code").read_all(read_code)
    };
    generate_parts(company);
    generate_customers(company);
    TradingSeason(company).trade();
    add_closing_stock(company);
    raise_exceeded_credit_limits(company);

    database.execute("INSERT INTO settings VALUES ('demo_scale','1')");
}
}
