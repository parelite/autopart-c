#include "storage/database/database.h"

#include <sqlite3.h>
#include <stdexcept>
#include <thread>

namespace autopart {
Database::Database(const std::filesystem::path& path) {
    const auto encoded_path = path.u8string();
    sqlite3* connection = nullptr;
    const int status = sqlite3_open_v2(
        reinterpret_cast<const char*>(encoded_path.c_str()),
        &connection,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr
    );
    connection_.reset(connection);

    if (status != SQLITE_OK) {
        throw std::runtime_error(connection ? sqlite3_errmsg(connection) : "Cannot open the database.");
    }

    sqlite3_busy_handler(connection, &Database::wait_for_lock, this);
    execute("PRAGMA foreign_keys=ON; PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL;");
}

void Database::execute(const std::string& script) {
    char* message = nullptr;
    if (sqlite3_exec(connection_.get(), script.c_str(), nullptr, nullptr, &message) == SQLITE_OK) {
        return;
    }

    const std::string error = message ? message : "Database operation failed.";
    sqlite3_free(message);
    throw std::runtime_error(error);
}

void Database::CloseConnection::operator()(sqlite3* connection) const {
    sqlite3_close(connection);
}

// SQLite's own busy timeout sleeps for up to 100 ms at a time, which stalls counters that post together.
int Database::wait_for_lock(void* database, int attempt_count) {
    auto& waiting = *static_cast<Database*>(database);
    const auto now = std::chrono::steady_clock::now();

    if (attempt_count == 0) {
        waiting.wait_started_ = now;
    }
    if (now - waiting.wait_started_ > std::chrono::seconds(5)) {
        return 0;
    }

    if (attempt_count < 50) {
        std::this_thread::yield();
    } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return 1;
}
}
