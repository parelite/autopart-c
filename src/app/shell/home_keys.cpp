#include "shell/home_keys.h"

#include <QSettings>
#include <QStringList>

namespace autopart::app {
namespace {
QString setting(int key) {
    return QString("home/F%1").arg(key);
}
}

QString default_module(int key) {
    static const QStringList modules{
        "sale",
        "suspends",
        "quotes",
        "credit",
        "customers",
        "products",
        "bin",
        "invoices",
        "orders",
        "ledger",
    };
    return modules.at(key - 1);
}

QString assigned_module(int key) {
    return QSettings().value(setting(key), default_module(key)).toString();
}

void assign_module(int key, const QString& module) {
    QSettings().setValue(setting(key), module);
}
}
