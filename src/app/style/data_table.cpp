#include "style/data_table.h"
#include "style/guarded.h"
#include "style/row_hover.h"
#include "style/theme.h"

#include <QHeaderView>
#include <QPainter>
#include <QTableWidget>

#include <algorithm>

namespace autopart::app {
namespace {
class DataTable : public QTableWidget {
public:
    DataTable(QWidget* parent, const QString& empty_message)
        : QTableWidget(parent), empty_message_(empty_message) {}

protected:
    void paintEvent(QPaintEvent* event) override {
        QTableWidget::paintEvent(event);
        if (rowCount() != 0) {
            return;
        }

        const QRect area = viewport()->rect().adjusted(24, 20, -24, -20);
        QPainter painter(viewport());
        painter.setPen(theme::muted);
        painter.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, empty_message_);
    }

private:
    QString empty_message_;
};

Qt::Alignment cell_alignment(bool is_numeric) {
    return (is_numeric ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter;
}

void configure(QTableWidget* table) {
    table->verticalHeader()->hide();
    table->verticalHeader()->setMinimumSectionSize(20);
    table->verticalHeader()->setDefaultSectionSize(22);
    table->horizontalHeader()->setMinimumHeight(24);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setMinimumSectionSize(60);
    table->horizontalHeader()->setStretchLastSection(true);

    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setWordWrap(false);
    table->setMinimumHeight(100);
    table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
}

void add_columns(QTableWidget* table, const std::vector<Column>& columns) {
    QVariantList numeric_columns;
    table->setColumnCount(static_cast<int>(columns.size()));

    for (const auto& column : columns) {
        const int column_index = static_cast<int>(numeric_columns.size());
        const int title_width = table->fontMetrics().horizontalAdvance(column.title);

        auto* heading = new QTableWidgetItem(column.title);
        heading->setTextAlignment(cell_alignment(column.is_numeric));
        table->setHorizontalHeaderItem(column_index, heading);
        table->setColumnWidth(column_index, std::max(column.width, title_width + 20));
        numeric_columns << column.is_numeric;
    }
    table->setProperty("numeric_columns", numeric_columns);
}

int rows_to_bottom(const QTableWidget* table) {
    const int rows_height = table->height() - table->horizontalHeader()->height() - 2;
    return std::max(0, rows_height / table->verticalHeader()->defaultSectionSize());
}
}

QTableWidget* data_table(QWidget* parent, const std::vector<Column>& columns, const QString& empty_message) {
    auto* table = new DataTable(parent, empty_message);
    configure(table);
    add_columns(table, columns);
    highlight_hovered_row(table);
    return table;
}

void stretch_column(QTableWidget* table, int column) {
    table->horizontalHeader()->setSectionResizeMode(column, QHeaderView::Stretch);
    table->horizontalHeader()->setStretchLastSection(false);
}

void fit_height_to_rows(QTableWidget* table, int row_count) {
    const int header_height = table->horizontalHeader()->minimumHeight();
    table->setMinimumHeight(0);
    table->setFixedHeight(header_height + row_count * table->verticalHeader()->defaultSectionSize() + 2);
}

void ruled_to_bottom(QTableWidget* table) {
    table->setProperty("ruled", true);
}

void set_rows(QTableWidget* table, const std::vector<QStringList>& values) {
    const auto numeric_columns = table->property("numeric_columns").toList();
    const int value_count = static_cast<int>(values.size());
    const bool is_ruled = table->property("ruled").toBool();

    table->setRowCount(is_ruled ? std::max(value_count, rows_to_bottom(table)) : value_count);
    table->setProperty("data_rows", value_count);

    for (int row = 0; row < table->rowCount(); ++row) {
        const bool is_data = row < value_count;
        const QStringList cells = is_data ? values[row] : QStringList();

        for (int column = 0; column < table->columnCount(); ++column) {
            auto* cell = new QTableWidgetItem(cells.value(column));
            cell->setTextAlignment(cell_alignment(numeric_columns[column].toBool()));
            cell->setFlags(is_data ? Qt::ItemIsSelectable | Qt::ItemIsEnabled : Qt::NoItemFlags);
            cell->setToolTip(cell->text());
            table->setItem(row, column, cell);
        }
    }
}

int data_rows(const QTableWidget* table) {
    return table->property("data_rows").toInt();
}

int selected_row(const QTableWidget* table) {
    const auto selection = table->selectionModel()->selectedRows();
    if (selection.isEmpty() || selection.front().row() >= data_rows(table)) {
        return -1;
    }
    return selection.front().row();
}

void select_row(QTableWidget* table, int row) {
    if (row < 0 || row >= data_rows(table)) {
        return;
    }
    table->selectRow(row);
    table->scrollToItem(table->item(row, 0));
}

void on_row_activated(QTableWidget* table, std::function<void()> action) {
    QObject::connect(table, &QTableWidget::itemActivated, table, guarded(table->window(), std::move(action)));
}
}
