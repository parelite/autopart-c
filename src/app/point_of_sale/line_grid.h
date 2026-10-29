#pragma once

#include "sales/sale.h"

#include <QWidget>

#include <functional>
#include <string>

class QLineEdit;
class QTableWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class LineGrid : public QWidget {
public:
    struct Events {
        std::function<void()> lines_changed;
        std::function<void(const std::string& part)> part_selected;
    };

    LineGrid(QWidget* parent, TradingStore& store, SaleDraft& draft, Events events);

    void refresh();
    void select_new_line();
    void focus_part();
    void load_part(const std::string& number);
    void use_price(const QString& price);
    void apply_edits();
    void remove_line();
    std::string selected_part() const;
    std::string typed_part() const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    TradingStore& store_;
    SaleDraft& draft_;
    Events events_;
    int editing_index_ = -1;
    QTableWidget* table_ = nullptr;
    QLineEdit* part_ = nullptr;
    QLineEdit* quantity_ = nullptr;
    QLineEdit* unit_price_ = nullptr;
    QLineEdit* discount_ = nullptr;

    void build_table();
    void build_entries();
    QLineEdit* add_entry(const char* name, const char* accessible_name);

    bool is_editing() const { return editing_index_ >= 0; }

    int new_line_index() const { return static_cast<int>(draft_.lines.size()); }

    int entry_row() const { return is_editing() ? editing_index_ : new_line_index(); }

    void place_entries();
    void select_line(int index);
    void fill_entries();
    void enter_part();
    void add_line();
    void edit_clicked_cell();
    void move_line(int step, QLineEdit* entry);
    bool handle_key(int key, QLineEdit* entry);
};
}
