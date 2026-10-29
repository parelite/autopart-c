#pragma once

#include "style/data_table.h"
#include "style/window.h"

#include <QStringList>

#include <functional>
#include <vector>

class QLabel;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

namespace autopart::app {
class SearchInput;

struct RecordList {
    QString title;
    std::vector<Column> columns;
    std::function<std::vector<QStringList>(const QString& typed, int limit)> search;
};

class RecordPicker : public Window {
public:
    RecordPicker(QWidget* owner, const RecordList& records, const QString& typed);

    const QStringList& chosen_row() const { return chosen_row_; }

private:
    RecordList records_;
    std::vector<QStringList> rows_;
    QStringList chosen_row_;
    SearchInput* search_;
    QTableWidget* results_;
    QLabel* hint_;
    QLabel* count_;
    QPushButton* select_;

    void build_search(QVBoxLayout* layout);
    void build_results(QVBoxLayout* layout);
    void build_actions(QVBoxLayout* layout);
    void show_first_matches(const QString& typed);
    void refresh();
    bool move_selection(int key);
    void choose();
};
}
