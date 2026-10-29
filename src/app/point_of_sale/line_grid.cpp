#include "point_of_sale/line_grid.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/data_table.h"
#include "style/guarded.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/text_conversion.h"

#include <QEvent>
#include <QHeaderView>
#include <QLineEdit>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace autopart::app {
namespace {
constexpr int part_column = 1;
constexpr int quantity_column = 3;
constexpr int unit_price_column = 4;
constexpr int discount_column = 5;

SaleLine part_line(const Part& part, int quantity, Money unit_price, int discount_basis_points) {
    return price_line(
        {part.number,
         part.description,
         part.location,
         quantity,
         unit_price,
         discount_basis_points,
         part.tax_basis_points}
    );
}
}

LineGrid::LineGrid(QWidget* parent, TradingStore& store, SaleDraft& draft, Events events)
    : QWidget(parent), store_(store), draft_(draft), events_(std::move(events)) {
    build_table();
    build_entries();
}

void LineGrid::build_table() {
    table_ = data_table(
        this,
        {{"Line", 46},
         {"Part Number", 140},
         {"Description", 200},
         {"Qty", 56, true},
         {"Unit ($)", 84, true},
         {"Disc %", 70, true},
         {"Ext ($)", 90, true},
         {"Tax %", 64, true},
         {"Bin", 74},
         {"Op", 52}}
    );
    table_->setObjectName("saleLines");
    table_->horizontalHeader()->setMinimumHeight(26);
    table_->verticalHeader()->setDefaultSectionSize(24);
    table_->setMinimumHeight(160);
    table_->setFocusPolicy(Qt::NoFocus);
    stretch_column(table_, 2);
    ruled_to_bottom(table_);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(table_);

    connect(table_, &QTableWidget::cellClicked, this, guarded(window(), [this] { edit_clicked_cell(); }));
    connect(table_->horizontalHeader(), &QHeaderView::sectionResized, this, &LineGrid::place_entries);
    connect(table_->horizontalScrollBar(), &QScrollBar::valueChanged, this, &LineGrid::place_entries);
    connect(table_->verticalScrollBar(), &QScrollBar::valueChanged, this, &LineGrid::place_entries);
}

void LineGrid::build_entries() {
    part_ = add_entry("partNumber", "Part number");
    part_->setPlaceholderText("Part number");
    uppercase(part_);
    on_enter(part_, [this] { enter_part(); });

    quantity_ = add_entry("lineQuantity", "Quantity");
    unit_price_ = add_entry("linePrice", "Unit price");
    discount_ = add_entry("lineDiscount", "Discount percent");
    for (auto* entry : {quantity_, unit_price_, discount_}) {
        entry->setAlignment(Qt::AlignRight);
        on_enter(entry, [this] { add_line(); });
    }

    table_->viewport()->installEventFilter(this);
}

QLineEdit* LineGrid::add_entry(const char* name, const char* accessible_name) {
    auto* entry = new QLineEdit(table_->viewport());
    entry->setObjectName(name);
    entry->setAccessibleName(accessible_name);
    entry->setProperty("cell", true);
    on_key_press(entry, [this, entry](int key) { return handle_key(key, entry); });
    return entry;
}

void LineGrid::refresh() {
    events_.lines_changed();

    std::vector<QStringList> rows;
    for (const auto& draft_line : draft_.lines) {
        const auto line = price_line(draft_line);
        rows.push_back(
            {QString::number(rows.size() + 1),
             to_qstring(line.part),
             to_qstring(line.description),
             QString::number(line.quantity),
             to_qstring(money(line.unit_price)),
             to_qstring(percentage(line.discount_basis_points)),
             to_qstring(money(line.net)),
             to_qstring(percentage(line.tax_basis_points)),
             to_qstring(line.location),
             to_qstring(draft_.operator_code)}
        );
    }
    rows.push_back({QString::number(rows.size() + 1)});

    const QSignalBlocker blocker(table_);
    set_rows(table_, rows);
    place_entries();
}

void LineGrid::place_entries() {
    const std::pair<QLineEdit*, int> entry_columns[]{
        {part_, part_column},
        {quantity_, quantity_column},
        {unit_price_, unit_price_column},
        {discount_, discount_column}
    };
    for (const auto& [entry, column] : entry_columns) {
        const auto cell = table_->model()->index(entry_row(), column);
        entry->setGeometry(table_->visualRect(cell).adjusted(0, 0, -1, -1));
        entry->show();
        entry->raise();
    }
}

bool LineGrid::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::Resize) {
        place_entries();
    }
    return QWidget::eventFilter(watched, event);
}

void LineGrid::select_new_line() {
    select_line(new_line_index());
}

void LineGrid::select_line(int index) {
    const QSignalBlocker blocker(table_);
    editing_index_ = index < new_line_index() ? index : -1;

    fill_entries();
    select_row(table_, entry_row());
    place_entries();
}

void LineGrid::fill_entries() {
    if (!is_editing()) {
        for (auto* entry : {part_, quantity_, unit_price_, discount_}) {
            entry->clear();
        }
        return;
    }

    const auto& line = draft_.lines.at(editing_index_);
    part_->setText(to_qstring(line.part));
    quantity_->setText(QString::number(line.quantity));
    unit_price_->setText(to_qstring(money(line.unit_price)));
    discount_->setText(to_qstring(percentage(line.discount_basis_points)));
    events_.part_selected(line.part);
}

void LineGrid::focus_part() {
    focus_field(part_);
    // The cells have no position until the new page is laid out.
    QTimer::singleShot(0, this, &LineGrid::place_entries);
}

void LineGrid::load_part(const std::string& number) {
    const auto part = store_.part(number);
    const int index = entry_row();

    if (is_editing()) {
        auto& line = draft_.lines.at(index);
        line = part_line(part, line.quantity, part.price, 0);
    } else {
        draft_.lines.push_back(part_line(part, 1, part.price, 0));
    }

    refresh();
    select_line(index);
    focus_field(quantity_);
}

void LineGrid::use_price(const QString& price) {
    if (!is_editing()) {
        return;
    }
    unit_price_->setText(price);
    focus_field(quantity_);
}

void LineGrid::apply_edits() {
    if (!is_editing()) {
        return;
    }

    const auto part = store_.part(typed_part());
    const int quantity = parse_quantity(trimmed_string(quantity_->text()));
    const Money unit_price = parse_money(trimmed_string(unit_price_->text()));
    const int discount_basis_points = static_cast<int>(parse_money(trimmed_string(discount_->text())));

    draft_.lines.at(editing_index_) = part_line(part, quantity, unit_price, discount_basis_points);
    refresh();
}

void LineGrid::remove_line() {
    const int index = is_editing() ? editing_index_ : selected_row(table_);
    if (index < 0 || index >= new_line_index()) {
        return;
    }

    draft_.lines.erase(draft_.lines.begin() + index);
    editing_index_ = -1;
    refresh();
    select_new_line();
    focus_field(part_);
}

std::string LineGrid::selected_part() const {
    if (!is_editing() || editing_index_ >= new_line_index()) {
        return {};
    }
    return draft_.lines.at(editing_index_).part;
}

std::string LineGrid::typed_part() const {
    return trimmed_string(part_->text());
}

void LineGrid::enter_part() {
    if (const auto number = resolve_part(window(), store_, typed_part())) {
        load_part(*number);
    }
}

void LineGrid::add_line() {
    if (typed_part().empty()) {
        focus_field(part_);
        return;
    }

    if (!is_editing()) {
        enter_part();
    }
    if (!is_editing()) {
        return;
    }

    apply_edits();
    select_new_line();
    focus_field(part_);
}

void LineGrid::edit_clicked_cell() {
    const int row = table_->currentRow();
    const int column = table_->currentColumn();
    if (row < 0 || row > new_line_index()) {
        return;
    }

    apply_edits();
    select_line(row);

    switch (column) {
    case part_column:
        focus_field(part_);
        break;
    case unit_price_column:
        focus_field(unit_price_);
        break;
    case discount_column:
        focus_field(discount_);
        break;
    default:
        focus_field(quantity_);
    }
}

void LineGrid::move_line(int step, QLineEdit* entry) {
    apply_edits();
    select_line(std::clamp(entry_row() + step, 0, new_line_index()));
    focus_field(entry);
}

bool LineGrid::handle_key(int key, QLineEdit* entry) {
    switch (key) {
    case Qt::Key_Up:
        move_line(-1, entry);
        return true;
    case Qt::Key_Down:
        move_line(1, entry);
        return true;
    case Qt::Key_Escape:
        select_line(entry_row());
        focus_field(entry);
        return true;
    default:
        return false;
    }
}
}
