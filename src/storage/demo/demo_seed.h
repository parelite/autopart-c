#pragma once

#include "storage/database/database.h"

namespace autopart::demo {
bool is_demo(Database& database);
void seed_demo(Database& database);
}
