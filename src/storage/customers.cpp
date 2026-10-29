#include "storage/database/word_search.h"
#include "storage/trading_store.h"

#include <stdexcept>

namespace autopart {
namespace {
const std::string select_customers =
    "SELECT code,name,address,city,postcode,state,sales_contact,telephone,accounts_contact,email,"
    "account_type,credit_limit,notes,branch FROM customers";

Customer read_customer(const Statement& row) {
    Customer customer;
    row.read_into(
        customer.code,
        customer.name,
        customer.address,
        customer.city,
        customer.postcode,
        customer.state,
        customer.sales_contact,
        customer.telephone,
        customer.accounts_contact,
        customer.email,
        customer.account_type,
        customer.credit_limit,
        customer.notes,
        customer.branch
    );
    return customer;
}
}

std::vector<Customer> TradingStore::customers(const std::string& search, int limit) {
    const WordSearch words(
        search,
        "code LIKE {word} OR name LIKE {word} OR address LIKE {word} OR city LIKE {word} OR postcode LIKE "
        "{word}",
        1
    );

    auto query = database_.prepare(
        select_customers + " WHERE 1=1" + words.filter() + " ORDER BY code" + words.limit()
    );
    words.bind(query, limit);
    return query.read_all(read_customer);
}

Customer TradingStore::customer(const std::string& code) {
    auto query = database_.prepare(select_customers + " WHERE code=?", code);
    query.require_row("Customer not found. Use Search or create a customer in Database.");
    return read_customer(query);
}

void TradingStore::save_customer(const Customer& customer) {
    if (customer.code.empty() || customer.name.empty() || customer.code.size() > 24 ||
        customer.name.size() > 160) {
        throw std::runtime_error("Enter a customer code and name (up to 24 and 160 characters).");
    }
    if (customer.credit_limit < 0 ||
        (customer.account_type != "CASH" && customer.account_type != "ACCOUNT")) {
        throw std::runtime_error("Select CASH or ACCOUNT and a nonnegative credit limit.");
    }

    const auto home_branch = customer.branch.empty() ? branch_.code : customer.branch;
    if (!find_branch(home_branch)) {
        throw std::runtime_error("Choose the customer's home branch from the branches listed.");
    }

    database_.run(
        R"SQL(INSERT INTO customers VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(code) DO UPDATE SET
        name=excluded.name,address=excluded.address,city=excluded.city,postcode=excluded.postcode,state=excluded.state,
        sales_contact=excluded.sales_contact,telephone=excluded.telephone,accounts_contact=excluded.accounts_contact,
        email=excluded.email,account_type=excluded.account_type,credit_limit=excluded.credit_limit,notes=excluded.notes,branch=excluded.branch)SQL",
        customer.code,
        customer.name,
        customer.address,
        customer.city,
        customer.postcode,
        customer.state,
        customer.sales_contact,
        customer.telephone,
        customer.accounts_contact,
        customer.email,
        customer.account_type,
        customer.credit_limit,
        customer.notes,
        home_branch
    );
}

std::vector<LedgerEntry> TradingStore::ledger(const std::string& customer) {
    auto query = database_.prepare(
        "SELECT l.reference,l.document,l.type,l.date,d.order_ref,l.amount,CASE WHEN l.type IN ('INV','CRN') "
        "THEN d.outstanding ELSE 0 END FROM ledger l JOIN documents d ON d.number=l.document WHERE "
        "l.customer=? ORDER BY l.id",
        customer
    );
    std::vector<LedgerEntry> entries;
    Money balance = 0;

    while (query.step()) {
        LedgerEntry entry;
        query.read_into(
            entry.reference,
            entry.document,
            entry.type,
            entry.date,
            entry.order_reference,
            entry.amount,
            entry.outstanding
        );
        balance += entry.amount;
        entry.balance = balance;
        entries.push_back(entry);
    }
    return entries;
}

Money TradingStore::account_balance(const std::string& customer) {
    return database_.prepare("SELECT COALESCE(SUM(amount),0) FROM ledger WHERE customer=?", customer)
        .first_integer();
}
}
