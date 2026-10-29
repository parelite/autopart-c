#pragma once

#include "sales/sale.h"

#include <QWidget>

class QLabel;

namespace autopart::app {
class StatusBar : public QWidget {
public:
    StatusBar(QWidget* parent, bool is_demo);

    void show_branch(const Branch& branch);

private:
    QLabel* branch_;
};
}
