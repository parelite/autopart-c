#include "pickers/record_picker.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/page_layout.h"
#include "style/search_input.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>

#include <algorithm>

namespace autopart::app {
namespace {
int rows_moved_by(int key) {
    switch (key) {
    case Qt::Key_Down:
        return 1;
    case Qt::Key_Up:
        return -1;
    case Qt::Key_PageDown:
        return 10;
    case Qt::Key_PageUp:
        return -10;
    default:
        return 0;
    }
}
}

RecordPicker::RecordPicker(QWidget* owner, const RecordList& records, const QString& typed)
    : Window(owner, records.title, 920, 600), records_(records) {
    setObjectName("recordPicker");

    auto* layout = page_layout(body());
    page_description(
        layout,
        "Type words from any column to filter; each word must match. Arrow keys move through the "
        "results; Enter selects."
    );
    build_search(layout);
    build_results(layout);
    build_actions(layout);

    show_first_matches(typed);
    focus_field(search_);
}

void RecordPicker::build_search(QVBoxLayout* layout) {
    search_ = new SearchInput(body(), "Search by code, name, description or postcode", [this] { refresh(); });
    search_->setObjectName("recordSearch");
    layout->addWidget(form_field(body(), "Search records", search_));

    hint_ = label(body(), "", "hint");
    layout->addWidget(hint_);

    on_enter(search_, [this] {
        search_->run_pending_search();
        choose();
    });
    on_key_press(search_, [this](int key) { return move_selection(key); });
}

void RecordPicker::build_results(QVBoxLayout* layout) {
    results_ = data_table(
        body(),
        records_.columns,
        "No matching records. Clear or change your search. If this list is empty, create a record in "
        "maintenance."
    );
    results_->setObjectName("searchResults");
    on_row_activated(results_, [this] { choose(); });
    layout->addWidget(results_, 1);
}

void RecordPicker::build_actions(QVBoxLayout* layout) {
    auto* actions = action_bar(layout);

    count_ = label(body(), "", "hint");
    actions->addWidget(count_, 1);
    actions->addWidget(button(body(), "Cancel", [this] { reject(); }));

    select_ = shortcut_button(body(), "Select record  F2", [this] { choose(); }, "primary");
    actions->addWidget(select_);
}

void RecordPicker::show_first_matches(const QString& typed) {
    search_->replace_text(typed);
    refresh();

    if (typed.isEmpty() || !rows_.empty()) {
        hint_->hide();
        return;
    }

    search_->replace_text({});
    refresh();
    hint_->setText(QString("No match for \"%1\". Showing all records.").arg(typed));
}

void RecordPicker::refresh() {
    constexpr int shown_limit = 500;
    rows_ = records_.search(search_->text().simplified(), shown_limit + 1);

    const bool has_more = rows_.size() > shown_limit;
    if (has_more) {
        rows_.resize(shown_limit);
    }

    set_rows(results_, rows_);
    select_row(results_, 0);
    select_->setEnabled(!rows_.empty());
    count_->setText(
        has_more ? QString("Showing the first %1 matching records. Keep typing to narrow the list.")
                       .arg(shown_limit)
                 : QString("Records: %1").arg(rows_.size())
    );
}

bool RecordPicker::move_selection(int key) {
    const int moved_rows = rows_moved_by(key);
    if (moved_rows == 0) {
        return false;
    }

    if (!rows_.empty()) {
        const int last_row = data_rows(results_) - 1;
        select_row(results_, std::clamp(selected_row(results_) + moved_rows, 0, last_row));
    }
    return true;
}

void RecordPicker::choose() {
    const int row = selected_row(results_);
    if (row < 0) {
        return;
    }
    chosen_row_ = rows_.at(row);
    accept();
}
}
