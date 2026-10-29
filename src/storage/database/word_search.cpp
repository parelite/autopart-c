#include "storage/database/word_search.h"

#include <sstream>

namespace autopart {
namespace {
std::string replace_word_token(std::string condition, const std::string& parameter) {
    const std::string token = "{word}";

    for (auto position = condition.find(token); position != std::string::npos;
         position = condition.find(token)) {
        condition.replace(position, token.size(), parameter);
    }
    return condition;
}
}

WordSearch::WordSearch(const std::string& search, const std::string& condition, int first_parameter)
    : first_parameter_(first_parameter) {
    std::istringstream words(search);
    std::string word;

    while (patterns_.size() < 8 && words >> word) {
        const auto parameter = "?" + std::to_string(first_parameter_ + patterns_.size());
        filter_ += " AND (" + replace_word_token(condition, parameter) + ")";
        patterns_.push_back("%" + word + "%");
    }
}

std::string WordSearch::limit() const {
    return " LIMIT ?" + std::to_string(first_parameter_ + patterns_.size());
}

void WordSearch::bind(Statement& query, int limit) const {
    int parameter = first_parameter_;
    for (const auto& pattern : patterns_) {
        query.bind(parameter++, pattern);
    }
    query.bind(parameter, limit > 0 ? limit : -1);
}
}
