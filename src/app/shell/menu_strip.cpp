#include "shell/menu_strip.h"
#include "shell/about.h"
#include "shell/home_keys.h"
#include "style/guarded.h"
#include "style/key_bindings.h"

#include <QHBoxLayout>
#include <QMenuBar>

namespace autopart::app {
MenuStrip::MenuStrip(QWidget* parent, const std::vector<Module>& modules, const MenuCommands& commands)
    : QWidget(parent), modules_(modules), menus_(new QMenuBar(this)) {
    setObjectName("menuStrip");
    setAttribute(Qt::WA_StyledBackground);
    menus_->setObjectName("mainMenus");

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 0, 8, 0);
    layout->setSpacing(0);
    layout->addWidget(menus_);
    layout->addStretch();

    build_file_menu(commands);
    build_sales_menu();
    build_stock_menu(commands);
    build_accounts_menu();
    build_help_menu();

    on_key(this, (Qt::CTRL | Qt::Key_B).toCombined(), commands.change_branch);
    on_key(this, (Qt::CTRL | Qt::Key_L).toCombined(), commands.log_out);
}

void MenuStrip::build_file_menu(const MenuCommands& commands) {
    auto* menu = menus_->addMenu("&File");
    add_command(menu, "Change branch...\tCtrl+B", commands.change_branch);
    add_command(menu, "Log out\tCtrl+L", commands.log_out);
    menu->addSeparator();
    add_command(menu, "Exit", commands.exit);
}

void MenuStrip::build_sales_menu() {
    auto* menu = menus_->addMenu("&Sales");
    add_module(menu, "Point of sale", "sale");
    add_module(menu, "Suspended sales", "suspends");
    add_module(menu, "Quotations", "quotes");
    add_module(menu, "Credit notes", "credit");
    menu->addSeparator();
    add_module(menu, "Invoice inquiry", "invoices");
}

void MenuStrip::build_stock_menu(const MenuCommands& commands) {
    auto* menu = menus_->addMenu("S&tock");
    add_module(menu, "Bin card", "bin");
    add_module(menu, "Adjust stock", "adjust");
    add_module(menu, "Products and prices", "products");
    menu->addSeparator();
    add_module(menu, "Orders", "orders");
    add_command(menu, "Suppliers", commands.open_suppliers);
}

void MenuStrip::build_accounts_menu() {
    auto* menu = menus_->addMenu("&Accounts");
    add_module(menu, "Customers", "customers");
    add_module(menu, "Account ledger", "ledger");
    add_module(menu, "Simulated card transactions", "cards");
}

void MenuStrip::build_help_menu() {
    auto* menu = menus_->addMenu("&Help");
    add_command(menu, "Keyboard shortcuts and about", [this] { about(window()); });
}

void MenuStrip::add_command(QMenu* menu, const QString& caption, std::function<void()> action) {
    connect(menu->addAction(caption), &QAction::triggered, this, guarded(this, std::move(action)));
}

void MenuStrip::add_module(QMenu* menu, const QString& caption, const QString& id) {
    auto* action = menu->addAction(caption);
    connect(action, &QAction::triggered, this, guarded(this, find_module(modules_, id)->open));
    module_actions_.emplace_back(id, action);
}

void MenuStrip::refresh_keys() {
    for (const auto& [id, action] : module_actions_) {
        QString caption = action->text().section('\t', 0, 0);

        for (int key = 1; key <= home_key_count; ++key) {
            if (assigned_module(key) == id) {
                caption += QString("\tF%1").arg(key);
                break;
            }
        }
        action->setText(caption);
    }
}
}
