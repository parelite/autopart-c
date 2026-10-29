#pragma once

#include "sales/sale.h"

#include <QMenu>

#include <functional>

namespace autopart::app {
class AccountMenu : public QMenu {
public:
    AccountMenu(QWidget* parent, const Operator& person, const Branch& branch);

    void add_command(const QString& caption, std::function<void()> action);
    void open_below(const QWidget* control);
};
}
