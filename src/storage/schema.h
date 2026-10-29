#pragma once

#include "storage/database/database.h"

namespace autopart {
void migrate_schema(Database& database);
}
