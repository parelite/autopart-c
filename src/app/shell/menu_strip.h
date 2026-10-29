#pragma once

#include "shell/module.h"

#include <QWidget>

#include <utility>

class QAction;
class QMenu;
class QMenuBar;

namespace autopart::app {
struct MenuCommands {
    std::function<void()> change_branch;
    std::function<void()> log_out;
    std::function<void()> exit;
    std::function<void()> open_suppliers;
};

class MenuStrip : public QWidget {
public:
    MenuStrip(QWidget* parent, const std::vector<Module>& modules, const MenuCommands& commands);

    void refresh_keys();

private:
    const std::vector<Module>& modules_;
    QMenuBar* menus_;
    std::vector<std::pair<QString, QAction*>> module_actions_;

    void build_file_menu(const MenuCommands& commands);
    void build_sales_menu();
    void build_stock_menu(const MenuCommands& commands);
    void build_accounts_menu();
    void build_help_menu();
    void add_command(QMenu* menu, const QString& caption, std::function<void()> action);
    void add_module(QMenu* menu, const QString& caption, const QString& id);
};
}
