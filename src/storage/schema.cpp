#include "storage/schema.h"
#include "storage/database/transaction.h"

#include <array>
#include <cstdint>
#include <stdexcept>

namespace autopart {
namespace {
const char* const create_tables = R"SQL(
        CREATE TABLE settings (key TEXT PRIMARY KEY, value TEXT NOT NULL);
        CREATE TABLE customers (
            code TEXT PRIMARY KEY COLLATE NOCASE, name TEXT NOT NULL, address TEXT NOT NULL,
            city TEXT NOT NULL, postcode TEXT NOT NULL, state TEXT NOT NULL,
            sales_contact TEXT NOT NULL, telephone TEXT NOT NULL, accounts_contact TEXT NOT NULL,
            email TEXT NOT NULL, account_type TEXT NOT NULL CHECK(account_type IN ('CASH','ACCOUNT')),
            credit_limit INTEGER NOT NULL CHECK(credit_limit >= 0), notes TEXT NOT NULL);
        CREATE TABLE parts (
            number TEXT PRIMARY KEY COLLATE NOCASE, description TEXT NOT NULL, location TEXT NOT NULL,
            price INTEGER NOT NULL CHECK(price >= 0), list_price INTEGER NOT NULL CHECK(list_price >= 0),
            tax_bp INTEGER NOT NULL CHECK(tax_bp BETWEEN 0 AND 10000), stock INTEGER NOT NULL CHECK(stock >= 0));
        CREATE TABLE sequences (type TEXT PRIMARY KEY, next INTEGER NOT NULL);
        INSERT INTO sequences VALUES ('INVOICE', 98), ('CREDIT', 17), ('QUOTE', 1), ('SUSPEND', 1);
        CREATE TABLE documents (
            number TEXT PRIMARY KEY, type TEXT NOT NULL, customer TEXT NOT NULL REFERENCES customers(code),
            name TEXT NOT NULL, address TEXT NOT NULL, city TEXT NOT NULL, postcode TEXT NOT NULL, state TEXT NOT NULL,
            operator TEXT NOT NULL, order_ref TEXT NOT NULL, delivery TEXT NOT NULL, comments TEXT NOT NULL,
            date TEXT NOT NULL, time TEXT NOT NULL, source_invoice TEXT NOT NULL DEFAULT '',
            goods INTEGER NOT NULL, tax INTEGER NOT NULL, total INTEGER NOT NULL, outstanding INTEGER NOT NULL,
            request_id TEXT NOT NULL UNIQUE);
        CREATE TABLE lines (
            document TEXT NOT NULL REFERENCES documents(number), line INTEGER NOT NULL,
            part TEXT NOT NULL REFERENCES parts(number), description TEXT NOT NULL, location TEXT NOT NULL,
            quantity INTEGER NOT NULL CHECK(quantity > 0), unit_price INTEGER NOT NULL,
            discount_bp INTEGER NOT NULL, tax_bp INTEGER NOT NULL, net INTEGER NOT NULL, tax INTEGER NOT NULL,
            credited INTEGER NOT NULL DEFAULT 0 CHECK(credited >= 0 AND credited <= quantity),
            reason TEXT NOT NULL DEFAULT '', source_line INTEGER NOT NULL DEFAULT 0,
            PRIMARY KEY(document, line));
        CREATE TABLE tenders (
            id INTEGER PRIMARY KEY, document TEXT NOT NULL REFERENCES documents(number),
            method TEXT NOT NULL, amount INTEGER NOT NULL CHECK(amount > 0), reference TEXT NOT NULL);
        CREATE TABLE payment_requests (request_id TEXT PRIMARY KEY);
        CREATE TABLE ledger (
            id INTEGER PRIMARY KEY, customer TEXT NOT NULL REFERENCES customers(code),
            document TEXT NOT NULL REFERENCES documents(number), reference TEXT NOT NULL,
            type TEXT NOT NULL, date TEXT NOT NULL, amount INTEGER NOT NULL);
        CREATE TABLE movements (
            id INTEGER PRIMARY KEY, part TEXT NOT NULL REFERENCES parts(number), date TEXT NOT NULL,
            type TEXT NOT NULL, document TEXT NOT NULL, quantity INTEGER NOT NULL, balance INTEGER NOT NULL,
            description TEXT NOT NULL);
        CREATE TABLE drafts (
            id TEXT PRIMARY KEY, kind TEXT NOT NULL, customer TEXT NOT NULL REFERENCES customers(code),
            operator TEXT NOT NULL, order_ref TEXT NOT NULL, delivery TEXT NOT NULL, comments TEXT NOT NULL,
            date TEXT NOT NULL, total INTEGER NOT NULL);
        CREATE TABLE draft_lines (
            draft TEXT NOT NULL REFERENCES drafts(id) ON DELETE CASCADE, line INTEGER NOT NULL,
            part TEXT NOT NULL, description TEXT NOT NULL, location TEXT NOT NULL, quantity INTEGER NOT NULL,
            unit_price INTEGER NOT NULL, discount_bp INTEGER NOT NULL, tax_bp INTEGER NOT NULL,
            PRIMARY KEY(draft, line));
        CREATE INDEX documents_customer ON documents(customer, date);
        CREATE INDEX ledger_customer ON ledger(customer, id);
        CREATE INDEX movements_part ON movements(part, id);
        PRAGMA user_version=1;
    )SQL";

const char* const add_operators = R"SQL(
        CREATE TABLE operators (code TEXT PRIMARY KEY COLLATE NOCASE, name TEXT NOT NULL);
        INSERT INTO operators VALUES ('ADM','Administrator');
        PRAGMA user_version=2;
    )SQL";

const char* const add_operator_pins = R"SQL(
        ALTER TABLE operators ADD COLUMN pin_hash TEXT NOT NULL DEFAULT '';
        PRAGMA user_version=3;
    )SQL";

const char* const add_branches = R"SQL(
        CREATE TABLE branches (
            code TEXT PRIMARY KEY COLLATE NOCASE, name TEXT NOT NULL, address TEXT NOT NULL DEFAULT '',
            city TEXT NOT NULL DEFAULT '', postcode TEXT NOT NULL DEFAULT '', state TEXT NOT NULL DEFAULT '',
            telephone TEXT NOT NULL DEFAULT '');
        INSERT INTO branches(code,name) VALUES ('BR01','Main branch');
        CREATE TABLE branch_stock (
            branch TEXT NOT NULL COLLATE NOCASE REFERENCES branches(code),
            part TEXT NOT NULL COLLATE NOCASE REFERENCES parts(number),
            location TEXT NOT NULL DEFAULT '', stock INTEGER NOT NULL DEFAULT 0 CHECK(stock >= 0),
            PRIMARY KEY(branch, part));
        INSERT INTO branch_stock SELECT 'BR01', number, location, stock FROM parts;
        ALTER TABLE parts DROP COLUMN location;
        ALTER TABLE parts DROP COLUMN stock;
        ALTER TABLE customers ADD COLUMN branch TEXT NOT NULL DEFAULT 'BR01';
        ALTER TABLE documents ADD COLUMN branch TEXT NOT NULL DEFAULT 'BR01';
        ALTER TABLE movements ADD COLUMN branch TEXT NOT NULL DEFAULT 'BR01';
        ALTER TABLE drafts ADD COLUMN branch TEXT NOT NULL DEFAULT 'BR01';
        CREATE TABLE branch_sequences (branch TEXT NOT NULL COLLATE NOCASE, type TEXT NOT NULL, next INTEGER NOT NULL,
            PRIMARY KEY(branch, type));
        INSERT INTO branch_sequences SELECT 'BR01', type, next FROM sequences;
        DROP TABLE sequences;
        ALTER TABLE branch_sequences RENAME TO sequences;
        CREATE INDEX movements_branch_part ON movements(branch, part, id);
        CREATE INDEX documents_branch ON documents(branch, date);
        CREATE INDEX lines_part ON lines(part);
        PRAGMA user_version=4;
    )SQL";

const char* const index_documents_by_date = R"SQL(
        CREATE INDEX documents_date ON documents(date DESC, number DESC);
        PRAGMA user_version=5;
    )SQL";

const char* const add_suppliers_and_orders = R"SQL(
        CREATE TABLE suppliers (
            code TEXT PRIMARY KEY COLLATE NOCASE, name TEXT NOT NULL, address TEXT NOT NULL DEFAULT '',
            city TEXT NOT NULL DEFAULT '', postcode TEXT NOT NULL DEFAULT '', telephone TEXT NOT NULL DEFAULT '',
            email TEXT NOT NULL DEFAULT '', account_reference TEXT NOT NULL DEFAULT '');
        CREATE TABLE orders (
            number TEXT PRIMARY KEY, kind TEXT NOT NULL CHECK(kind IN ('SUPPLIER','BRANCH')),
            branch TEXT NOT NULL COLLATE NOCASE REFERENCES branches(code), source TEXT NOT NULL COLLATE NOCASE,
            status TEXT NOT NULL CHECK(status IN ('OPEN','PART','RECEIVED','CANCELLED')),
            reference TEXT NOT NULL, customer TEXT NOT NULL, operator TEXT NOT NULL, date TEXT NOT NULL,
            due_date TEXT NOT NULL, comments TEXT NOT NULL, request_id TEXT NOT NULL UNIQUE);
        CREATE TABLE order_lines (
            order_number TEXT NOT NULL REFERENCES orders(number), line INTEGER NOT NULL,
            part TEXT NOT NULL COLLATE NOCASE REFERENCES parts(number), description TEXT NOT NULL,
            quantity INTEGER NOT NULL CHECK(quantity > 0),
            received INTEGER NOT NULL DEFAULT 0 CHECK(received >= 0 AND received <= quantity),
            unit_cost INTEGER NOT NULL DEFAULT 0 CHECK(unit_cost >= 0), PRIMARY KEY(order_number, line));
        CREATE INDEX orders_branch ON orders(branch, date DESC, number DESC);
        CREATE INDEX orders_source ON orders(source, kind);
        CREATE INDEX order_lines_part ON order_lines(part);
        PRAGMA user_version=6;
    )SQL";

const std::array migrations{
    create_tables,
    add_operators,
    add_operator_pins,
    add_branches,
    index_documents_by_date,
    add_suppliers_and_orders
};

std::int64_t schema_version(Database& database) {
    return database.prepare("PRAGMA user_version").first_integer();
}
}

void migrate_schema(Database& database) {
    const auto current_version = schema_version(database);
    const auto latest_version = static_cast<std::int64_t>(migrations.size());

    if (current_version > latest_version) {
        throw std::runtime_error("This database was created by a newer AutoPart version.");
    }
    if (current_version == latest_version) {
        return;
    }

    Transaction transaction(database);
    // Another counter may have upgraded the database while this one waited for the lock.
    for (auto version = schema_version(database); version < latest_version; ++version) {
        database.execute(migrations.at(static_cast<std::size_t>(version)));
    }
    transaction.commit();
}
}
