#pragma once

#include "sales/part.h"
#include "storage/database/database.h"

#include <string>

namespace autopart::demo {
class MovementWriter {
public:
    explicit MovementWriter(Database& database);

    void write(const std::string& branch, const std::string& part, const Movement& movement);

private:
    Statement insert_;
};
}
