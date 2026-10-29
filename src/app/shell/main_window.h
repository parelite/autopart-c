#pragma once

#include "sales/sale.h"
#include "shell/current_sale.h"
#include "shell/module.h"

#include <QWidget>

class QLabel;
class QStackedWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class AccountChip;
class KeyGrid;
class MenuStrip;
class RecentDocuments;
class SignInPage;
class StatusBar;
class TitleBar;

class MainWindow : public QWidget {
public:
    explicit MainWindow(TradingStore& store, const std::string& branch = "");

    bool signed_in() const;

    const Operator& signed_in_operator() const { return operator_; }

    bool switch_branch(const std::string& code);
    bool sign_out();

    QString assigned(int key) const;
    void assign_key(int key, const QString& module);

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    bool nativeEvent(const QByteArray& type, void* message, qintptr* result) override;

private:
    TradingStore& store_;
    CurrentSale sale_;
    std::vector<Module> modules_;
    Operator operator_;

    TitleBar* title_bar_ = nullptr;
    QLabel* branch_ = nullptr;
    AccountChip* account_ = nullptr;
    QStackedWidget* pages_ = nullptr;
    SignInPage* sign_in_ = nullptr;
    QWidget* workspace_ = nullptr;
    MenuStrip* menu_strip_ = nullptr;
    KeyGrid* key_grid_ = nullptr;
    RecentDocuments* recent_documents_ = nullptr;
    StatusBar* status_bar_ = nullptr;

    void build_title_bar();
    void build_pages();
    void build_workspace();
    QWidget* build_home_page();

    void show_sign_in();
    void show_workspace(const Operator& person);
    void show_branch();
    void show_account_menu();
    void refresh_keys();
    void change_branch();
    void change_pin();
    bool close_other_windows();
};
}
