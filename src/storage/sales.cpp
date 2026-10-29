#include "storage/database/transaction.h"
#include "storage/document_records.h"
#include "storage/trading_store.h"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace autopart {
namespace {
void check_tender(const Tender& tender, Money due) {
    static const std::array<std::string, 5> methods{
        "Cash", "Cheque", "Card (simulated)", "Klipboard Money (simulated)", "Pay by link (simulated)"
    };

    if (tender.amount <= 0 || tender.amount > 1000000000) {
        throw std::runtime_error("Payment amount is outside the supported range.");
    }
    if (std::find(methods.begin(), methods.end(), tender.method) == methods.end()) {
        throw std::runtime_error("Unknown payment method.");
    }
    if (due <= 0) {
        throw std::runtime_error("The sale is already fully tendered.");
    }
    if (tender.method != "Cash" && tender.amount > due) {
        throw std::runtime_error("Only cash can exceed the balance due.");
    }
}

Money balance_after_tenders(Money due, const std::vector<Tender>& tenders) {
    for (const auto& tender : tenders) {
        check_tender(tender, due);
        due -= std::min(tender.amount, due);
    }
    return due;
}
}

std::string TradingStore::post_sale(const SaleDraft& draft, const std::vector<Tender>& tenders) {
    if (draft.request_id.empty()) {
        throw std::runtime_error("A sale request identifier is required.");
    }

    Transaction transaction(database_);
    if (const auto posted = posted_document(draft.request_id)) {
        transaction.commit();
        return *posted;
    }

    check_sale(draft);
    const auto customer = this->customer(draft.customer);
    const auto totals = total_lines(draft.lines);
    const auto outstanding = balance_after_tenders(totals.total, tenders);
    check_payment_terms(customer, outstanding);

    const Document invoice{
        .number = next_number("INVOICE"),
        .type = "INVOICE",
        .date = today(),
        .time = time_now(),
        .customer = customer,
        .operator_code = draft.operator_code,
        .order_reference = draft.order_reference,
        .delivery = draft.delivery,
        .comments = draft.comments,
        .totals = totals,
        .outstanding = outstanding,
        .branch = branch_.code
    };
    insert_document(database_, invoice, draft.request_id);

    int position = 0;
    for (const auto& line : draft.lines) {
        insert_line(database_, invoice.number, ++position, issue_line(invoice, line));
    }

    insert_document_ledger_entry(database_, invoice);
    post_tenders(invoice, tenders);
    delete_draft(draft.recovered_draft);
    transaction.commit();
    return invoice.number;
}

void TradingStore::check_sale(const SaleDraft& draft) {
    if (draft.lines.empty()) {
        throw std::runtime_error("Add at least one part before selling.");
    }
    if (draft.operator_code.empty()) {
        throw std::runtime_error("Enter an operator code.");
    }
    find_operator(draft.operator_code);

    if (draft.recovered_draft.empty()) {
        return;
    }
    database_.prepare("SELECT 1 FROM drafts WHERE id=?", draft.recovered_draft)
        .require_row("This suspended transaction has already been completed.");
}

void TradingStore::check_payment_terms(const Customer& customer, Money outstanding) {
    if (customer.account_type == "CASH" && outstanding > 0) {
        throw std::runtime_error("Payment must cover the total for a cash account.");
    }
    if (customer.account_type == "ACCOUNT" &&
        account_balance(customer.code) + outstanding > customer.credit_limit) {
        throw std::runtime_error("This sale would exceed the customer's credit limit.");
    }
}

SaleLine TradingStore::issue_line(const Document& invoice, SaleLine line) {
    const auto issued = part(line.part);
    if (issued.stock < line.quantity) {
        throw std::runtime_error(
            "Insufficient free stock for " + line.part + " at " + branch_.code +
            ". Available: " + std::to_string(issued.stock) + "."
        );
    }

    line.part = issued.number;
    line.description = issued.description;
    line.location = issued.location;
    if (line.tax_basis_points != issued.tax_basis_points) {
        throw std::runtime_error(
            "The tax rate changed for " + line.part + ". Remove and re-add the line before posting."
        );
    }

    change_stock(
        {.branch = branch_.code,
         .part = line.part,
         .type = "ISS",
         .document = invoice.number,
         .quantity = -line.quantity,
         .description = invoice.customer.name}
    );
    return price_line(line);
}

void TradingStore::post_tenders(const Document& invoice, const std::vector<Tender>& tenders) {
    Money balance = invoice.totals.total;

    for (auto tender : tenders) {
        // Change given on a cash tender is not revenue.
        tender.amount = std::min(balance, tender.amount);
        balance -= tender.amount;
        insert_payment(database_, {invoice.number, invoice.customer.code, invoice.date, tender});
    }
}

void TradingStore::receive_payment(
    const std::string& invoice_number, Money amount, const std::string& method, const std::string& request_id
) {
    if (request_id.empty()) {
        throw std::runtime_error("Payment request identifier is required.");
    }

    Transaction transaction(database_);
    if (database_.prepare("SELECT 1 FROM payment_requests WHERE request_id=?", request_id).step()) {
        transaction.commit();
        return;
    }

    const auto invoice = document(invoice_number);
    if (invoice.type != "INVOICE" || amount <= 0 || amount > invoice.outstanding) {
        throw std::runtime_error(
            "Payment must be greater than zero and no more than the outstanding invoice balance."
        );
    }
    if (method != "Cash" && method != "Cheque" && method != "Klipboard Money (simulated)") {
        throw std::runtime_error("Unknown payment method.");
    }

    database_.run("INSERT INTO payment_requests VALUES (?)", request_id);
    settle_invoice(invoice.number, amount);
    insert_payment(database_, {invoice.number, invoice.customer.code, today(), {method, amount, request_id}});
    transaction.commit();
}

void TradingStore::settle_invoice(const std::string& invoice, Money amount) {
    database_.run("UPDATE documents SET outstanding=outstanding-? WHERE number=?", amount, invoice);
}
}
