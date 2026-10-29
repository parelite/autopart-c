#pragma once

#include <QStringList>

#include <functional>
#include <vector>

class QTableWidget;
class QWidget;

namespace autopart::app {
struct Column {
    QString title;
    int width;
    bool is_numeric = false;
};

QTableWidget* data_table(
    QWidget* parent, const std::vector<Column>& columns, const QString& empty_message = "No records to show."
);
void stretch_column(QTableWidget* table, int column);
void fit_height_to_rows(QTableWidget* table, int row_count);
void ruled_to_bottom(QTableWidget* table);

void set_rows(QTableWidget* table, const std::vector<QStringList>& values);
int data_rows(const QTableWidget* table);
int selected_row(const QTableWidget* table);
void select_row(QTableWidget* table, int row);
void on_row_activated(QTableWidget* table, std::function<void()> action);
}
