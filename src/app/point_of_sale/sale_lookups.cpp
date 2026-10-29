#include "point_of_sale/sale_lookups.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/text_conversion.h"

namespace autopart::app {
void show_sales_today(QWidget* owner, TradingStore& store) {
    const auto documents = store.documents_today();
    std::vector<QStringList> rows;
    for (const auto& document : documents) {
        rows.push_back(
            {to_qstring(document.number),
             to_qstring(document.customer),
             to_qstring(document.type),
             to_qstring(money(document.total))}
        );
    }

    const int index = choose_row(
        owner,
        to_qstring("Sales Today: " + today() + "  " + store.branch().code),
        {{"Document", 160}, {"Account", 140}, {"Type", 140}, {"Total (USD)", 150, true}},
        rows
    );
    if (index >= 0) {
        invoice_inquiry(owner, store, documents.at(index).number);
    }
}

void show_contacts(QWidget* owner, TradingStore& store, const std::string& customer_code) {
    const auto customer = store.customer(customer_code);
    choose_row(
        owner,
        "Customer Contacts",
        {{"Contact", 140}, {"Name", 220}, {"Telephone / email", 300}},
        {{"Sales", to_qstring(customer.sales_contact), to_qstring(customer.telephone)},
         {"Accounts", to_qstring(customer.accounts_contact), to_qstring(customer.email)}}
    );
}

void show_stock_usage(QWidget* owner, TradingStore& store, const std::string& part) {
    std::vector<QStringList> rows;
    for (const auto& movement : store.movements(part)) {
        if (movement.type != "ISS") {
            continue;
        }
        rows.push_back(
            {to_qstring(movement.date), to_qstring(movement.document), QString::number(-movement.quantity)}
        );
    }

    choose_row(
        owner,
        to_qstring("Stock Usage: " + part),
        {{"Date", 170}, {"Invoice", 300}, {"Quantity sold", 160, true}},
        rows
    );
}
}
