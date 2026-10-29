#include "style/row_hover.h"
#include "style/data_table.h"
#include "style/theme.h"

#include <QCursor>
#include <QEvent>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QTableWidget>

namespace autopart::app {
namespace {
class RowHoverFilter : public QObject {
public:
    explicit RowHoverFilter(QTableWidget* table) : QObject(table), table_(table) {}

protected:
    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::Leave) {
            show_hovered(-1);
        } else if (event->type() == QEvent::MouseMove || event->type() == QEvent::Enter) {
            show_hovered(row_under_cursor());
        }
        return false;
    }

private:
    QTableWidget* table_;

    int row_under_cursor() const {
        const int row = table_->rowAt(table_->viewport()->mapFromGlobal(QCursor::pos()).y());
        return row < data_rows(table_) ? row : -1;
    }

    void show_hovered(int row) {
        table_->viewport()->setCursor(row >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        if (table_->property("hover_row").toInt() == row) {
            return;
        }
        table_->setProperty("hover_row", row);
        table_->viewport()->update();
    }
};

class RowHoverDelegate : public QStyledItemDelegate {
public:
    explicit RowHoverDelegate(QTableWidget* table) : QStyledItemDelegate(table), table_(table) {}

    void
    paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        QStyleOptionViewItem cell = option;
        cell.state &= ~QStyle::State_MouseOver;

        const bool is_selected = option.state & QStyle::State_Selected;
        if (!is_selected && index.row() == table_->property("hover_row").toInt()) {
            // The alternate-row stripe is painted with the cell and would cover the highlight.
            cell.features &= ~QStyleOptionViewItem::Alternate;
            painter->fillRect(option.rect, theme::hover);
        }
        QStyledItemDelegate::paint(painter, cell, index);
    }

private:
    QTableWidget* table_;
};
}

void highlight_hovered_row(QTableWidget* table) {
    table->setProperty("hover_row", -1);
    table->setMouseTracking(true);
    table->viewport()->setMouseTracking(true);
    table->setItemDelegate(new RowHoverDelegate(table));
    table->viewport()->installEventFilter(new RowHoverFilter(table));
}
}
