#include "shell/main_window.h"
#include "screens.h"
#include "shell/account_chip.h"
#include "shell/account_menu.h"
#include "shell/change_pin_window.h"
#include "shell/counter_branch.h"
#include "shell/home_keys.h"
#include "shell/key_grid.h"
#include "shell/menu_strip.h"
#include "shell/recent_documents.h"
#include "shell/sign_in_page.h"
#include "shell/status_bar.h"
#include "storage/trading_store.h"
#include "style/guarded.h"
#include "style/label.h"
#include "style/message.h"
#include "style/page_layout.h"
#include "style/text_conversion.h"
#include "style/title_bar.h"
#include "style/window.h"

#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace autopart::app {
MainWindow::MainWindow(TradingStore& store, const std::string& branch)
    : store_(store), sale_(this, store), modules_(all_modules(this, store, sale_)) {
    setObjectName("workspace");
    setWindowTitle("AutoPart");
    setMinimumSize(1024, 680);
    resize(QSize(1440, 900).boundedTo(screen()->availableGeometry().size() - QSize(48, 72)));
    Window::home = this;

    build_title_bar();
    build_pages();
    status_bar_ = new StatusBar(this, store_.is_demo());

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(title_bar_);
    layout->addWidget(pages_, 1);
    layout->addWidget(status_bar_);

    restore_branch(store_, branch);
    show_branch();
    refresh_keys();
    recent_documents_->refresh();
    show_sign_in();
}

void MainWindow::build_title_bar() {
    title_bar_ = new TitleBar(this, "AutoPart", TitleBar::Style::branded);

    branch_ = new QLabel(title_bar_);
    branch_->setObjectName("titleContext");
    branch_->setToolTip("The branch this counter trades at. File > Change branch (Ctrl+B) moves it.");

    account_ = new AccountChip(title_bar_);
    connect(account_, &QAbstractButton::clicked, this, guarded(this, [this] { show_account_menu(); }));

    auto* content = title_bar_->content();
    content->addStretch();
    content->addWidget(branch_, 0, Qt::AlignVCenter);
    content->addSpacing(10);
    content->addWidget(account_, 0, Qt::AlignVCenter);
}

void MainWindow::build_pages() {
    pages_ = new QStackedWidget(this);
    sign_in_ = new SignInPage(pages_, store_, [this](const Operator& person) { show_workspace(person); });
    pages_->addWidget(sign_in_);
    build_workspace();
    pages_->addWidget(workspace_);
}

void MainWindow::build_workspace() {
    workspace_ = new QWidget(pages_);
    const MenuCommands commands{
        .change_branch = [this] { change_branch(); },
        .log_out = [this] { sign_out(); },
        .exit = [this] { close(); },
        .open_suppliers = [this] { supplier_maintenance(this, store_); },
    };
    menu_strip_ = new MenuStrip(workspace_, modules_, commands);

    auto* scroller = new QScrollArea(workspace_);
    scroller->setWidgetResizable(true);
    scroller->setWidget(build_home_page());

    auto* layout = new QVBoxLayout(workspace_);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(menu_strip_);
    layout->addWidget(scroller, 1);
}

QWidget* MainWindow::build_home_page() {
    auto* page = new QWidget(this);
    auto* help =
        label(page, "Press a function key, or right-click a button to change what it opens.", "hint");
    help->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto* heading = new QHBoxLayout;
    heading->addWidget(label(page, "Main menu", "title"));
    heading->addStretch();
    heading->addWidget(help, 1);

    key_grid_ =
        new KeyGrid(page, modules_, [this](int key, const QString& module) { assign_key(key, module); });
    recent_documents_ = new RecentDocuments(page, store_);

    auto* layout = page_layout(page);
    layout->setContentsMargins(12, 10, 12, 8);
    layout->addLayout(heading);
    layout->addWidget(key_grid_);
    layout->addSpacing(4);
    layout->addWidget(recent_documents_, 1);
    return page;
}

bool MainWindow::signed_in() const {
    return pages_->currentWidget() == workspace_;
}

void MainWindow::show_sign_in() {
    account_->hide();
    pages_->setCurrentWidget(sign_in_);
    sign_in_->reset();
}

void MainWindow::show_workspace(const Operator& person) {
    operator_ = person;
    Window::operator_code = person.code;
    account_->show_operator(person);
    account_->show();

    pages_->setCurrentWidget(workspace_);
    recent_documents_->refresh();
    key_grid_->focus_first_key();
}

bool MainWindow::sign_out() {
    if (!close_other_windows()) {
        return false;
    }

    operator_ = {};
    Window::operator_code.clear();
    show_sign_in();
    return true;
}

bool MainWindow::close_other_windows() {
    for (auto* widget : QApplication::topLevelWidgets()) {
        const auto type = widget->windowType();
        if (widget == this || !widget->isVisible() || type == Qt::Popup || type == Qt::ToolTip) {
            continue;
        }
        if (!widget->close()) {
            return false;
        }
    }
    return true;
}

void MainWindow::show_branch() {
    const auto& current = store_.branch();
    const auto caption =
        QString::fromUtf8("%1  ·  %2").arg(to_qstring(current.code), to_qstring(current.name));

    branch_->setText(caption);
    sign_in_->show_branch(caption);
    status_bar_->show_branch(current);
}

bool MainWindow::switch_branch(const std::string& code) {
    if (code == store_.branch().code) {
        return true;
    }
    if (!close_other_windows()) {
        return false;
    }

    move_to_branch(store_, code);
    show_branch();
    recent_documents_->refresh();
    return true;
}

void MainWindow::change_branch() {
    if (const auto code = choose_branch(this, store_)) {
        switch_branch(*code);
    }
}

void MainWindow::show_account_menu() {
    AccountMenu menu(this, operator_, store_.branch());
    menu.add_command("Change PIN...", [this] { change_pin(); });
    menu.add_command("Log out\tCtrl+L", [this] { sign_out(); });
    menu.open_below(account_);
}

void MainWindow::change_pin() {
    ChangePinWindow window(this, store_, operator_);
    if (window.exec() == QDialog::Accepted) {
        inform(this, "Your PIN has been changed.");
    }
}

QString MainWindow::assigned(int key) const {
    return assigned_module(key);
}

void MainWindow::assign_key(int key, const QString& module) {
    assign_module(key, module);
    refresh_keys();
}

void MainWindow::refresh_keys() {
    key_grid_->refresh();
    menu_strip_->refresh_keys();
}

bool MainWindow::nativeEvent(const QByteArray& type, void* message, qintptr* result) {
    return title_bar_->native_event(message, result) || QWidget::nativeEvent(type, message, result);
}

void MainWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::ActivationChange && isActiveWindow()) {
        guarded(this, [this] { recent_documents_->refresh(); })();
    }
    QWidget::changeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    event->setAccepted(sale_.leave());
}
}
