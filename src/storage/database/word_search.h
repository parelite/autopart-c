#pragma once

#include "storage/database/statement.h"

#include <string>
#include <vector>

namespace autopart {
class WordSearch {
public:
    WordSearch(const std::string& search, const std::string& condition, int first_parameter);

    const std::string& filter() const { return filter_; }

    std::string limit() const;
    void bind(Statement& query, int limit) const;

private:
    int first_parameter_;
    std::string filter_;
    std::vector<std::string> patterns_;
};
}
