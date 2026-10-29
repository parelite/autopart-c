#include "point_of_sale/pos_window.h"
#include "point_of_sale/customer_step.h"
#include "point_of_sale/end_step.h"
#include "point_of_sale/inquiry_step.h"
#include "point_of_sale/product_step.h"
#include "point_of_sale/sale_lookups.h"
#include "point_of_sale/side_panel.h"
#include "point_of_sale/step_header.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/command_button.h"
#include "style/icon.h"
#include "style/key_bindings.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/text_conversion.h"

#include <QAbstractButton>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QVBoxLayout>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace autopart::app {
PosWindow::PosWindow(QWidget* owner, TradingStore& store)
    : Window(owner, "Point of Sale", 1320, 860), store_(store) {
    setObjectName("pointOfSale");

    draft_.request_id = request_key();
    if (!operator_code.empty()) {
        draft_.operator_code = operator_code;
    }
    const auto customers = store_.customers("", 1);
    draft_.customer = customers.empty() ? "" : customers.front().code;

    bind_keys();
    build();
}

void PosWindow::bind_keys() {
    on_sale_key(Qt::Key_F2, [this] { sell(); });
    on_sale_key(Qt::Key_F3, [this] { remove_line(); });
    on_key(this, Qt::Key_F5, [this] { search(); });
    on_sale_key(Qt::Key_F6, [this] { order_part(); });
    on_sale_key(Qt::Key_F7, [this] { open_product(); });
    on_sale_key(Qt::Key_F8, [this] { save("QUOTE"); });
    on_sale_key(Qt::Key_F9, [this] { save("SUSPEND"); });
    on_key(this, Qt::Key_F11, [this] { change_page(page_ - 1); });
    on_key(this, Qt::Key_F12, [this] { change_page(page_ + 1); });
}

void PosWindow::on_sale_key(int key, std::function<void()> action) {
    on_key(this, key, [this, action = std::move(action)] {
        if (page_ != customer_page) {
            action();
        }
    });
}

void PosWindow::build() {
    auto* page = reset_body();
    step_ = nullptr;
    product_step_ = nullptr;

    auto* layout = page_layout(page);
    layout->setContentsMargins(16, 10, 16, 8);
    layout->setSpacing(10);

    const auto sale_state =
        draft_.recovered_draft.empty() ? "New sale" : "Recovered " + draft_.recovered_draft;
    layout->addWidget(new StepHeader(page, page_, to_qstring(sale_state), [this](int requested_page) {
        change_page(requested_page);
    }));

    auto* work = new QHBoxLayout;
    work->setSpacing(14);
    layout->addLayout(work, 1);

    step_ = build_step(page);
    work->addWidget(step_, 1);
    work->addWidget(build_side_panel(page));

    build_commands(layout);
    show_body();
    focus_entry();
}

SaleStep* PosWindow::build_step(QWidget* page) {
    switch (page_) {
    case customer_page:
        return new CustomerStep(page, store_, draft_, last_invoice_, [this] { build(); });
    case product_page:
        product_step_ = new ProductStep(page, store_, draft_);
        return product_step_;
    case end_page:
        return new EndStep(page, store_.customer(draft_.customer), draft_);
    default:
        return new InquiryStep(page, inquiry_step_entries());
    }
}

QWidget* PosWindow::build_side_panel(QWidget* page) {
    const std::pair<QString, std::vector<SideEntry>> sections[]{
        {"Customer", customer_entries()}, {"Product", product_entries()}, {"Inquiries", inquiry_entries()}
    };
    auto* panel = new SidePanel(page);
    int section_index = 0;

    for (const auto& [title, entries] : sections) {
        const bool is_open = section_index == open_section_;
        panel->add_section(title, is_open, [this, section_index] { toggle_section(section_index); });
        if (is_open) {
            panel->add_numbered_entries(entries);
        }
        ++section_index;
    }

    panel->add_footer(
        [this] { show_sales_today(this, store_); },
        {{"Backorders", [this] { order_book(this, store_); }},
         {"Suspends", [this] { recover_saved("SUSPEND"); }},
         {"Quotes", [this] { recover_saved("QUOTE"); }},
         {"Picknotes", {}}}
    );
    return panel;
}

void PosWindow::build_commands(QVBoxLayout* layout) {
    auto* actions = action_bar(layout);
    command_button(actions, "Quit", Icon::quit, [this] { reject(); });

    if (page_ == customer_page) {
        command_button(actions, "Prev Address  F2", Icon::previous, {});
        command_button(actions, "Next Address  F3", Icon::next, {});
        command_button(actions, "Save Address  F4", Icon::save, {});
        command_button(actions, "Search  F5", Icon::search, [this] { search(); });
        actions->addStretch();
        command_button(actions, "Products  F12", Icon::next, [this] { change_page(product_page); }, true);
        return;
    }

    command_button(actions, "Sell  F2", Icon::sell, [this] { sell(); }, true);
    command_button(actions, "Remove  F3", Icon::remove, [this] { remove_line(); });
    command_button(actions, "Picture  F4", Icon::picture, {});
    command_button(actions, "Catalogue  F5", Icon::catalogue, [this] { search(); });
    command_button(actions, "Order  F6", Icon::folder, [this] { order_part(); });
    command_button(actions, "Full  F7", Icon::document, [this] { open_product(); });
    command_button(actions, "Quote  F8", Icon::edit, [this] { save("QUOTE"); });
    command_button(actions, "Suspend  F9", Icon::save, [this] { save("SUSPEND"); });
    actions->addStretch();
    command_button(actions, "Previous  F11", Icon::previous, [this] { change_page(page_ - 1); });
    auto* next = command_button(actions, "Next  F12", Icon::next, [this] { change_page(page_ + 1); });
    next->setEnabled(page_ < inquiry_page);
}

std::vector<SideEntry> PosWindow::customer_entries() {
    return {
        {"Account Inquiry", [this] { open_ledger(); }},
        {"Cash Posting", [this] { open_ledger(); }},
        {"Contacts", [this] { show_contacts(this, store_, draft_.customer); }},
        {"Incoming Orders", [this] { open_customer_orders(); }},
        {"Quotations", [this] { recover_saved("QUOTE"); }},
        {"Suspended Trans", [this] { recover_saved("SUSPEND"); }}
    };
}

std::vector<SideEntry> PosWindow::product_entries() {
    return {
        {"Alternatives", {}},
        {"Bin Card", [this] { open_bin_card(); }},
        {"Full", [this] { open_product(); }},
        {"Import Parts", {}},
        {"Lost Sale", {}},
        {"Margins", {}},
        {"Part Notes", [this] { show_part_notes(); }},
        {"Usages", [this] { show_stock_usage(this, store_, current_part()); }},
        {"Web Links", {}}
    };
}

std::vector<SideEntry> PosWindow::inquiry_entries() {
    return {
        {"Invoice Inquiry", [this] { invoice_inquiry(this, store_); }},
        {"Account Inquiry", [this] { open_ledger(); }},
        {"Bin Card", [this] { open_bin_card(); }}
    };
}

std::vector<SideEntry> PosWindow::inquiry_step_entries() {
    return {
        {"Account Inquiry", [this] { open_ledger(); }},
        {"Invoice Inquiry", [this] { invoice_inquiry(this, store_); }},
        {"Bin Card Inquiry", [this] { open_bin_card(); }},
        {"Customer File Maintenance", [this] { customer_maintenance(this, store_, draft_.customer); }},
        {"Product and Price File", [this] { open_product(); }},
        {"Suspended Transactions", [this] { recover_saved("SUSPEND"); }},
        {"Quotations", [this] { recover_saved("QUOTE"); }}
    };
}

void PosWindow::open_page(int page) {
    page_ = page;
    open_section_ = std::min(page, 2);
    build();
}

void PosWindow::change_page(int page) {
    capture();
    if (page > customer_page && draft_.customer.empty()) {
        throw std::runtime_error("Choose a customer first.");
    }
    open_page(std::clamp<int>(page, customer_page, inquiry_page));
}

void PosWindow::toggle_section(int section) {
    capture();
    open_section_ = open_section_ == section ? -1 : section;
    build();
}

void PosWindow::capture() {
    if (step_) {
        step_->capture();
    }
}

void PosWindow::focus_entry() {
    if (step_) {
        step_->focus_entry();
    }
}

void PosWindow::search() {
    if (page_ > product_page) {
        change_page(product_page);
    }
    if (step_) {
        step_->search();
    }
}

void PosWindow::remove_line() {
    if (product_step_) {
        product_step_->remove_line();
    }
}

void PosWindow::order_part() {
    capture();
    auto part = product_step_ ? product_step_->typed_part() : std::string{};
    if (part.empty()) {
        part = current_part();
    }
    new_order(this, store_, part, draft_.customer);
}

void PosWindow::sell() {
    capture();
    if (draft_.lines.empty()) {
        throw std::runtime_error("Add at least one part before selling.");
    }
    if (!confirm_operator()) {
        return;
    }

    const auto invoice_number = take_payment(this, store_, draft_);
    if (!invoice_number) {
        return;
    }
    last_invoice_ = *invoice_number;
    invoice_viewer(this, store_.document(last_invoice_));
    reset_sale();
}

void PosWindow::save(const std::string& kind) {
    capture();
    if (!confirm_operator()) {
        return;
    }

    const auto draft_id = store_.save_draft(draft_, kind);
    const std::string recovery_place = kind == "QUOTE" ? "Quotes." : "Suspends.";
    inform(this, to_qstring(draft_id + " saved. Recover it from " + recovery_place));
    reset_sale();
}

void PosWindow::reset_sale() {
    SaleDraft next_sale;
    next_sale.customer = draft_.customer;
    next_sale.operator_code = draft_.operator_code;
    next_sale.request_id = request_key();

    draft_ = std::move(next_sale);
    open_page(customer_page);
}

void PosWindow::recover(SaleDraft draft) {
    draft_ = std::move(draft);
    open_page(product_page);
}

void PosWindow::recover_saved(const std::string& kind) {
    if (!draft_.lines.empty()) {
        throw std::runtime_error("Suspend or complete the current sale before recovering another.");
    }
    if (auto saved_draft = choose_draft(this, store_, kind)) {
        recover(std::move(*saved_draft));
    }
}

bool PosWindow::confirm_operator() {
    const auto code = resolve_operator(this, store_, draft_.operator_code);
    if (!code) {
        return false;
    }

    draft_.operator_code = *code;
    if (step_) {
        step_->show_operator();
    }
    return true;
}

std::string PosWindow::current_part() const {
    const auto selected_part = product_step_ ? product_step_->selected_part() : std::string{};
    if (!selected_part.empty() || draft_.lines.empty()) {
        return selected_part;
    }
    return draft_.lines.back().part;
}

void PosWindow::open_ledger() {
    capture();
    account_ledger(this, store_, draft_.customer);
}

void PosWindow::open_customer_orders() {
    capture();
    order_book(this, store_, draft_.customer);
}

void PosWindow::open_bin_card() {
    bin_card(this, store_, current_part());
}

void PosWindow::open_product() {
    product_maintenance(this, store_, current_part());
}

void PosWindow::show_part_notes() {
    if (!product_step_) {
        return;
    }
    const QString last_sale = product_step_->last_sale();
    inform(this, last_sale.isEmpty() ? "No notes for this part." : last_sale);
}

bool PosWindow::leave() {
    if (draft_.lines.empty()) {
        return true;
    }

    const auto answer =
        ask(this,
            "Unposted sale",
            "Suspend the current sale before leaving?\n\nYes: save in Suspends.\nNo: discard this unposted "
            "sale.\nCancel: continue editing.");
    if (answer == Answer::cancel || (answer == Answer::yes && !suspend())) {
        return false;
    }

    draft_.lines.clear();
    return true;
}

bool PosWindow::suspend() {
    try {
        capture();
        if (!confirm_operator()) {
            return false;
        }
        store_.save_draft(draft_, "SUSPEND");
        return true;
    } catch (const std::exception& error) {
        report_error(this, error);
        return false;
    }
}

void PosWindow::reject() {
    if (leave()) {
        Window::reject();
    }
}

void PosWindow::closeEvent(QCloseEvent* event) {
    if (!leave()) {
        event->ignore();
        return;
    }
    event->accept();
    Window::reject();
}

void PosWindow::keyPressEvent(QKeyEvent* event) {
    // QDialog closes on Escape, which here only undoes a line edit.
    if (event->key() != Qt::Key_Escape) {
        Window::keyPressEvent(event);
    }
}
}
