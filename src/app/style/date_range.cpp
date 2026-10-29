#include "style/date_range.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/text_conversion.h"

#include <QDate>
#include <QLineEdit>

#include <stdexcept>

namespace autopart::app {
namespace {
bool is_empty_or_date(const std::string& typed) {
    return typed.empty() || QDate::fromString(to_qstring(typed), "yyyy-MM-dd").isValid();
}
}

DateRange::DateRange(QWidget* parent, std::function<void()> entered)
    : QObject(parent), from_(date_input(parent)), to_(date_input(parent)) {
    on_enter(from_, entered);
    on_enter(to_, entered);
}

void DateRange::clear() {
    from_->clear();
    to_->clear();
}

void DateRange::set_enabled(bool enabled) {
    from_->setEnabled(enabled);
    to_->setEnabled(enabled);
}

void DateRange::require_valid() const {
    const auto first = trimmed_string(from_->text());
    const auto last = trimmed_string(to_->text());
    const bool is_reversed = !first.empty() && !last.empty() && first > last;

    if (!is_empty_or_date(first) || !is_empty_or_date(last) || is_reversed) {
        throw std::runtime_error("Enter valid dates as YYYY-MM-DD, with the from date before the to date.");
    }
}

bool DateRange::includes(const std::string& date) const {
    const auto first = trimmed_string(from_->text());
    const auto last = trimmed_string(to_->text());
    return (first.empty() || date >= first) && (last.empty() || date <= last);
}
}
