#pragma once

#include "style/icon.h"

#include <QString>

#include <functional>
#include <vector>

class QWidget;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class CurrentSale;

struct Module {
    QString id;
    QString caption;
    QString description;
    Icon icon;
    std::function<void()> open;
};

std::vector<Module> all_modules(QWidget* home, TradingStore& store, CurrentSale& sale);
const Module* find_module(const std::vector<Module>& modules, const QString& id);
}
