#include "storage/database/statement.h"

#include <sqlite3.h>
#include <stdexcept>

namespace autopart {
Statement::Statement(sqlite3* database, const std::string& sql) : database_(database) {
    if (sqlite3_prepare_v2(database_, sql.c_str(), -1, &statement_, nullptr) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(database_));
    }
}

Statement::~Statement() {
    sqlite3_finalize(statement_);
}

Statement& Statement::bind(int index, const std::string& value) {
    if (sqlite3_bind_text(statement_, index, value.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(database_));
    }
    return *this;
}

Statement& Statement::bind(int index, std::int64_t value) {
    if (sqlite3_bind_int64(statement_, index, value) != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(database_));
    }
    return *this;
}

bool Statement::step() {
    const int status = sqlite3_step(statement_);

    if (status != SQLITE_ROW && status != SQLITE_DONE) {
        throw std::runtime_error(sqlite3_errmsg(database_));
    }
    return status == SQLITE_ROW;
}

void Statement::execute() {
    while (step()) {
    }
    sqlite3_reset(statement_);
}

void Statement::require_row(const char* missing_message) {
    if (!step()) {
        throw std::runtime_error(missing_message);
    }
}

std::string Statement::text(int column) const {
    const auto* characters = sqlite3_column_text(statement_, column);
    return characters ? reinterpret_cast<const char*>(characters) : "";
}

std::int64_t Statement::integer(int column) const {
    return sqlite3_column_int64(statement_, column);
}

std::optional<std::string> Statement::first_text() {
    if (!step()) {
        return {};
    }
    return text(0);
}

std::int64_t Statement::first_integer() {
    return step() ? integer(0) : 0;
}

void Statement::read_column(int column, std::string& field) const {
    field = text(column);
}

void Statement::read_column(int column, std::int64_t& field) const {
    field = integer(column);
}

void Statement::read_column(int column, int& field) const {
    field = static_cast<int>(integer(column));
}
}
