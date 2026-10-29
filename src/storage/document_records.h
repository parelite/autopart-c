#pragma once

#include "sales/customer.h"
#include "sales/document.h"
#include "storage/database/database.h"

#include <string>

namespace autopart {
struct Payment {
    std::string document;
    std::string customer;
    std::string date;
    Tender tender;
};

void insert_document(Database& database, const Document& document, const std::string& request_id);
void insert_line(Database& database, const std::string& document, int position, const SaleLine& line);
void insert_tender(Database& database, const std::string& document, const Tender& tender);
void insert_ledger_entry(Database& database, const std::string& customer, const LedgerEntry& entry);
void insert_document_ledger_entry(Database& database, const Document& document);
void insert_payment(Database& database, const Payment& payment);
}
