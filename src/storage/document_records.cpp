#include "storage/document_records.h"

namespace autopart {
void insert_document(Database& database, const Document& document, const std::string& request_id) {
    database.run(
        "INSERT INTO documents VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
        document.number,
        document.type,
        document.customer.code,
        document.customer.name,
        document.customer.address,
        document.customer.city,
        document.customer.postcode,
        document.customer.state,
        document.operator_code,
        document.order_reference,
        document.delivery,
        document.comments,
        document.date,
        document.time,
        document.source_invoice,
        document.totals.goods,
        document.totals.tax,
        document.totals.total,
        document.outstanding,
        request_id,
        document.branch
    );
}

void insert_line(Database& database, const std::string& document, int position, const SaleLine& line) {
    database.run(
        "INSERT INTO lines VALUES (?,?,?,?,?,?,?,?,?,?,?,0,?,?)",
        document,
        position,
        line.part,
        line.description,
        line.location,
        line.quantity,
        line.unit_price,
        line.discount_basis_points,
        line.tax_basis_points,
        line.net,
        line.tax,
        line.reason,
        line.source_line
    );
}

void insert_tender(Database& database, const std::string& document, const Tender& tender) {
    database.run(
        "INSERT INTO tenders(document,method,amount,reference) VALUES (?,?,?,?)",
        document,
        tender.method,
        tender.amount,
        tender.reference
    );
}

void insert_ledger_entry(Database& database, const std::string& customer, const LedgerEntry& entry) {
    database.run(
        "INSERT INTO ledger(customer,document,reference,type,date,amount) VALUES (?,?,?,?,?,?)",
        customer,
        entry.document,
        entry.reference,
        entry.type,
        entry.date,
        entry.amount
    );
}

void insert_document_ledger_entry(Database& database, const Document& document) {
    insert_ledger_entry(
        database,
        document.customer.code,
        {.reference = document.number,
         .document = document.number,
         .type = document.type == "INVOICE" ? "INV" : "CRN",
         .date = document.date,
         .amount = document.totals.total}
    );
}

void insert_payment(Database& database, const Payment& payment) {
    insert_tender(database, payment.document, payment.tender);
    insert_ledger_entry(
        database,
        payment.customer,
        {.reference = payment.tender.method,
         .document = payment.document,
         .type = "CSH",
         .date = payment.date,
         .amount = -payment.tender.amount}
    );
}
}
