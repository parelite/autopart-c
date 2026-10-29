#include "shell/module.h"
#include "screens.h"
#include "shell/card_transactions.h"
#include "shell/current_sale.h"

#include <algorithm>

namespace autopart::app {
namespace {
void open_customers(QWidget* home, TradingStore& store, const std::string& customer) {
    customer.empty() ? customer_maintenance(home, store) : customer_maintenance(home, store, customer);
}

void open_products(QWidget* home, TradingStore& store, const std::string& part) {
    part.empty() ? product_maintenance(home, store) : product_maintenance(home, store, part);
}

void open_bin_card(QWidget* home, TradingStore& store, const std::string& part) {
    part.empty() ? bin_card(home, store) : bin_card(home, store, part);
}

void open_ledger(QWidget* home, TradingStore& store, const std::string& customer) {
    customer.empty() ? account_ledger(home, store) : account_ledger(home, store, customer);
}
}

std::vector<Module> all_modules(QWidget* home, TradingStore& store, CurrentSale& sale) {
    return {
        {"sale", "Point of Sale", "Customer, parts and payment", Icon::sell, [&sale] { sale.open(); }},
        {"suspends",
         "Suspended Sales",
         "Pick up a sale that was put on hold",
         Icon::save,
         [&sale] { sale.recover("SUSPEND"); }},
        {"quotes",
         "Quotations",
         "Turn a saved quote into a sale",
         Icon::edit,
         [&sale] { sale.recover("QUOTE"); }},
        {"credit",
         "Credit Notes",
         "Return parts against an invoice",
         Icon::back,
         [home, &store] { credit_notes(home, store); }},
        {"customers",
         "Customers",
         "Accounts, contacts and notes",
         Icon::account,
         [home, &store, &sale] { open_customers(home, store, sale.customer()); }},
        {"products",
         "Products and Prices",
         "Part file, price levels and stock",
         Icon::catalogue,
         [home, &store, &sale] { open_products(home, store, sale.part()); }},
        {"bin",
         "Bin Card",
         "Stock movements for a part",
         Icon::stock,
         [home, &store, &sale] { open_bin_card(home, store, sale.part()); }},
        {"invoices",
         "Invoice Inquiry",
         "Find, reprint or credit a document",
         Icon::document,
         [home, &store] { invoice_inquiry(home, store); }},
        {"adjust",
         "Adjust Stock",
         "Correct a part's stock balance",
         Icon::refresh,
         [home, &store, &sale] { stock_adjustment(home, store, sale.part()); }},
        {"orders",
         "Orders",
         "Order from suppliers and other branches",
         Icon::folder,
         [home, &store] { order_book(home, store); }},
        {"ledger",
         "Account Ledger",
         "Balance, payments and statements",
         Icon::cash,
         [home, &store, &sale] { open_ledger(home, store, sale.customer()); }},
        {"cards", "Card Transactions", "Simulated card and pay-by-link payments", Icon::card, [home, &store] {
             card_transactions(home, store);
         }},
    };
}

const Module* find_module(const std::vector<Module>& modules, const QString& id) {
    const auto found = std::ranges::find(modules, id, &Module::id);
    return found == modules.end() ? nullptr : &*found;
}
}
