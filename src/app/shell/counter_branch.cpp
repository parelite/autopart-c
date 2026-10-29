#include "shell/counter_branch.h"
#include "storage/trading_store.h"
#include "style/text_conversion.h"

#include <QSettings>

namespace autopart::app {
namespace {
bool try_branch(TradingStore& store, const std::string& code) {
    if (code.empty()) {
        return false;
    }
    try {
        store.set_branch(code);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
}

void restore_branch(TradingStore& store, const std::string& requested) {
    if (!try_branch(store, requested)) {
        try_branch(store, QSettings().value("branch").toString().toStdString());
    }
}

void move_to_branch(TradingStore& store, const std::string& code) {
    store.set_branch(code);
    QSettings().setValue("branch", to_qstring(store.branch().code));
}
}
