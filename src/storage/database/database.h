#pragma once

#include "storage/database/statement.h"

#include <chrono>
#include <filesystem>
#include <memory>
#include <string>

namespace autopart {
class Database {
public:
    explicit Database(const std::filesystem::path& path);

    template <class... Values> Statement prepare(const std::string& sql, const Values&... values) {
        return Statement(connection_.get(), sql, values...);
    }

    template <class... Values> void run(const std::string& sql, const Values&... values) {
        prepare(sql, values...).execute();
    }

    void execute(const std::string& script);

private:
    struct CloseConnection {
        void operator()(sqlite3* connection) const;
    };

    static int wait_for_lock(void* database, int attempt_count);

    std::unique_ptr<sqlite3, CloseConnection> connection_;
    std::chrono::steady_clock::time_point wait_started_;
};
}
