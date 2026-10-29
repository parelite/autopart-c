#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct sqlite3;
struct sqlite3_stmt;

namespace autopart {
class Statement {
public:
    Statement(sqlite3* database, const std::string& sql);

    template <class... Values>
    Statement(sqlite3* database, const std::string& sql, const Values&... values) : Statement(database, sql) {
        bind_all(values...);
    }

    ~Statement();
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    Statement& bind(int index, const std::string& value);
    Statement& bind(int index, std::int64_t value);

    template <class... Values> Statement& bind_all(const Values&... values) {
        int index = 0;
        (bind(++index, values), ...);
        return *this;
    }

    bool step();
    void execute();
    void require_row(const char* missing_message);

    std::string text(int column) const;
    std::int64_t integer(int column) const;

    std::optional<std::string> first_text();
    std::int64_t first_integer();

    template <class... Fields> void read_into(Fields&... fields) const {
        int column = 0;
        (read_column(column++, fields), ...);
    }

    template <class Row> std::vector<Row> read_all(Row (*read_row)(const Statement&)) {
        std::vector<Row> rows;
        while (step()) {
            rows.push_back(read_row(*this));
        }
        return rows;
    }

private:
    void read_column(int column, std::string& field) const;
    void read_column(int column, std::int64_t& field) const;
    void read_column(int column, int& field) const;

    sqlite3* database_;
    sqlite3_stmt* statement_ = nullptr;
};
}
