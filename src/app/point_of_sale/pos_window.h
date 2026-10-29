#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <functional>
#include <string>
#include <vector>

class QCloseEvent;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class ProductStep;
class SaleStep;
struct SideEntry;

class PosWindow : public Window {
public:
    PosWindow(QWidget* owner, TradingStore& store);

    void recover(SaleDraft draft);
    // False when the user chose to keep editing.
    bool leave();
    void focus_entry();
    void reset_sale();
    std::string current_part() const;

    const std::string& customer() const { return draft_.customer; }

protected:
    void reject() override;
    void keyPressEvent(QKeyEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    enum Page { customer_page, product_page, end_page, inquiry_page };

    TradingStore& store_;
    SaleDraft draft_;
    int page_ = customer_page;
    int open_section_ = 0;
    std::string last_invoice_;
    SaleStep* step_ = nullptr;
    ProductStep* product_step_ = nullptr;

    void bind_keys();
    void on_sale_key(int key, std::function<void()> action);
    void build();
    SaleStep* build_step(QWidget* page);
    QWidget* build_side_panel(QWidget* page);
    void build_commands(QVBoxLayout* layout);
    std::vector<SideEntry> customer_entries();
    std::vector<SideEntry> product_entries();
    std::vector<SideEntry> inquiry_entries();
    std::vector<SideEntry> inquiry_step_entries();

    void open_page(int page);
    void change_page(int page);
    void toggle_section(int section);
    void capture();
    void search();
    void remove_line();
    void order_part();
    void sell();
    void save(const std::string& kind);
    void recover_saved(const std::string& kind);
    bool confirm_operator();
    bool suspend();

    void open_ledger();
    void open_customer_orders();
    void open_bin_card();
    void open_product();
    void show_part_notes();
};
}
