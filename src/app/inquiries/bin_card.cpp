#include "inquiries/bin_card.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/csv_export.h"
#include "style/data_table.h"
#include "style/date_range.h"
#include "style/filter_bar.h"
#include "style/form_field.h"
#include "style/guarded.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

namespace autopart::app {
namespace {
bool is_sale_or_credit(const Movement& movement) {
    return movement.type == "ISS" || movement.type == "CRN";
}

std::string csv_line(const Movement& movement) {
    return movement.date + ',' + movement.type + ',' + csv_text(movement.document) + ',' +
           std::to_string(movement.quantity) + ',' + std::to_string(movement.balance) + ',' +
           csv_text(movement.description) + '\n';
}
}

BinCard::BinCard(TradingStore& store, const std::string& part_number)
    : Window(home, "Bin card", 1180, 800), store_(store) {
    setObjectName("binCard");

    auto* layout = page_layout(body());
    page_description(layout, "Stock history, availability and source documents for a part.");
    build_part(layout, part_number);
    summary_ = std::make_unique<StockSummary>(layout);
    build_filters(layout);
    build_movements(layout);
    build_actions(layout);

    refresh();
    focus_field(part_);
}

void BinCard::build_part(QVBoxLayout* layout, const std::string& part_number) {
    auto* selection = section(body(), "Part and location");
    auto* fields = new QHBoxLayout(selection);
    layout->addWidget(selection);

    part_ = input(selection, to_qstring(part_number));
    part_->setObjectName("binPart");
    uppercase(part_);
    on_enter(part_, [this] { enter_part(); });
    on_key_press(part_, [this](int key) { return enter_movements(key); });

    description_ = input(selection, {}, true);
    location_ = input(selection, {}, true);
    location_->setMaximumWidth(130);

    fields->addWidget(form_field(selection, "Part number", part_), 2);
    fields->addWidget(
        shortcut_button(selection, "Find part  F5", [this] { find_part(); }), 0, Qt::AlignBottom
    );
    fields->addWidget(form_field(selection, "Description", description_), 4);
    fields->addWidget(form_field(selection, "Bin location", location_), 1);
}

void BinCard::build_filters(QVBoxLayout* layout) {
    FilterBar filters(layout, "Filter movements");

    type_ = new QComboBox(filters.section());
    type_->setObjectName("movementType");
    type_->addItem("All movements", "");
    type_->addItem("Sales (ISS)", "ISS");
    type_->addItem("Credits (CRN)", "CRN");
    type_->addItem("Adjustments (ADJ)", "ADJ");
    type_->addItem("Receipts (REC)", "REC");
    type_->addItem("On order (PORD)", "PORD");
    type_->addItem("Transfers in (TRI)", "TRI");
    type_->addItem("Transfers out (TRO)", "TRO");

    dates_ = new DateRange(filters.section(), [this] { refresh(); });
    dates_->from()->setObjectName("movementStart");
    dates_->to()->setObjectName("movementEnd");
    today_only_ = new QCheckBox("Today only", filters.section());

    connect(type_, &QComboBox::currentIndexChanged, this, guarded(this, [this] { refresh(); }));
    connect(today_only_, &QCheckBox::toggled, this, guarded(this, [this] { toggle_today_only(); }));

    filters.add_field("Movement type", type_);
    filters.add_field("From date", dates_->from());
    filters.add_field("To date", dates_->to());
    filters.add(today_only_);
    filters.add_actions([this] { refresh(); }, [this] { reset_filters(); });
}

void BinCard::build_movements(QVBoxLayout* layout) {
    movements_ = data_table(
        body(),
        {{"Date", 115},
         {"Account", 100},
         {"Reference", 140},
         {"In", 65, true},
         {"Out", 65, true},
         {"Balance", 85, true},
         {"Type", 100},
         {"Order reference", 140},
         {"Description", 230}},
        "No movements match these filters. Reset the filters or choose another part."
    );
    movements_->setObjectName("stockMovements");
    on_row_activated(movements_, [this] { open_movement(); });
    connect(movements_, &QTableWidget::itemSelectionChanged, this, [this] {
        open_movement_->setEnabled(selected_row(movements_) >= 0);
    });
    layout->addWidget(movements_, 1);

    count_ = label(body(), "", "hint");
    layout->addWidget(count_);
}

void BinCard::build_actions(QVBoxLayout* layout) {
    auto* page = body();
    auto* actions = action_bar(layout);

    actions->addWidget(button(page, "Close", [this] { reject(); }));
    actions->addWidget(shortcut_button(page, "Previous part  F11", [this] { step_part(-1); }));
    actions->addWidget(shortcut_button(page, "Next part  F12", [this] { step_part(1); }));
    actions->addStretch();
    actions->addWidget(shortcut_button(page, "Export CSV  F6", [this] { export_movements(); }));
    actions->addWidget(shortcut_button(page, "Adjust stock  F4", [this] { adjust_stock(); }));

    open_movement_ = shortcut_button(page, "Open movement  F2", [this] { open_movement(); }, "primary");
    actions->addWidget(open_movement_);
}

void BinCard::find_part() {
    if (const auto chosen = choose_part(this, store_)) {
        show_part(*chosen);
    }
}

void BinCard::enter_part() {
    if (const auto number = resolve_part(this, store_, trimmed_string(part_->text()))) {
        show_part(*number);
    }
}

void BinCard::step_part(int direction) {
    if (const auto number = store_.adjacent_part(part_number_, direction)) {
        show_part(*number);
    }
}

void BinCard::show_part(const std::string& part_number) {
    part_->setText(to_qstring(part_number));
    refresh();
}

bool BinCard::enter_movements(int key) {
    if (key != Qt::Key_Down || visible_movements_.empty()) {
        return false;
    }
    movements_->setFocus();
    select_row(movements_, 0);
    return true;
}

void BinCard::toggle_today_only() {
    dates_->set_enabled(!today_only_->isChecked());
    refresh();
}

void BinCard::reset_filters() {
    const QSignalBlocker type_blocker(type_);
    const QSignalBlocker today_blocker(today_only_);

    type_->setCurrentIndex(0);
    today_only_->setChecked(false);
    dates_->clear();
    dates_->set_enabled(true);
    refresh();
}

void BinCard::refresh() {
    if (!today_only_->isChecked()) {
        dates_->require_valid();
    }

    const auto part = store_.part(trimmed_string(part_->text()));
    const auto movements = store_.movements(part.number);

    std::vector<Movement> visible_movements;
    std::vector<QStringList> rows;
    for (const auto& movement : movements) {
        if (!passes_filters(movement)) {
            continue;
        }
        visible_movements.push_back(movement);
        rows.push_back(movement_row(movement));
    }

    part_number_ = part.number;
    part_->setText(to_qstring(part.number));
    description_->setText(to_qstring(part.description));
    location_->setText(to_qstring(part.location));

    visible_movements_ = std::move(visible_movements);
    set_rows(movements_, rows);
    select_row(movements_, 0);
    open_movement_->setEnabled(!rows.empty());

    show_count();
    summary_->show(store_, part, movements);
}

void BinCard::show_count() {
    count_->setText(QString(
                        "%1 movements shown  |  %2 %3  |  Balances include all history at this branch. "
                        "On-order stock is not stock on hand."
    )
                        .arg(visible_movements_.size())
                        .arg(to_qstring(store_.branch().code), to_qstring(store_.branch().name)));
}

bool BinCard::passes_filters(const Movement& movement) const {
    const auto type = trimmed_string(type_->currentData().toString());
    if (!type.empty() && movement.type != type) {
        return false;
    }
    return today_only_->isChecked() ? movement.date == today() : dates_->includes(movement.date);
}

QStringList BinCard::movement_row(const Movement& movement) {
    QString account;
    QString order_reference;
    if (is_sale_or_credit(movement)) {
        const auto document = store_.document(movement.document);
        account = to_qstring(document.customer.code);
        order_reference = to_qstring(document.order_reference);
    }

    return {
        to_qstring(movement.date),
        account,
        to_qstring(movement.document),
        movement.quantity > 0 ? QString::number(movement.quantity) : "",
        movement.quantity < 0 ? QString::number(-movement.quantity) : "",
        QString::number(movement.balance),
        movement.type == "PORD" ? "On order" : to_qstring(movement.type),
        order_reference,
        to_qstring(movement.description)
    };
}

void BinCard::open_movement() {
    const int row = selected_row(movements_);
    if (row < 0) {
        return;
    }

    const auto& movement = visible_movements_.at(row);
    if (is_sale_or_credit(movement)) {
        invoice_inquiry(this, store_, movement.document);
        return;
    }
    if (is_in_order_book(movement)) {
        order_book(this, store_, "", movement.document);
        return;
    }

    const auto summary = movement.type + " stock movement\n" + movement.description + "\nQuantity " +
                         std::to_string(movement.quantity) + "; balance " + std::to_string(movement.balance);
    inform(this, to_qstring(summary));
}

bool BinCard::is_in_order_book(const Movement& movement) {
    const bool is_order_movement =
        movement.type == "PORD" || movement.type == "REC" || movement.type == "TRI" || movement.type == "TRO";
    if (!is_order_movement) {
        return false;
    }

    try {
        store_.order(movement.document);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void BinCard::adjust_stock() {
    if (stock_adjustment(this, store_, part_number_)) {
        refresh();
    }
}

void BinCard::export_movements() {
    std::string contents = "Date,Type,Reference,Quantity,Balance,Description\n";
    for (const auto& movement : visible_movements_) {
        contents += csv_line(movement);
    }

    const auto file_name = to_qstring(part_number_ + "-bin-card.csv");
    if (export_csv(this, {"Export bin card", file_name, "bin card", contents})) {
        inform(this, "Bin card exported.");
    }
}

void bin_card(QWidget* owner, TradingStore& store, const std::string& part) {
    const auto first_part = store.parts("", 1);
    if (first_part.empty()) {
        inform(owner, "No products yet. Create a product in Product and prices.");
        return;
    }

    auto number = part;
    try {
        store.part(number);
    } catch (const std::exception&) {
        number = first_part.front().number;
    }
    (new BinCard(store, number))->open_window();
}
}
