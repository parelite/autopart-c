#include "storage/database/transaction.h"
#include "storage/document_records.h"
#include "storage/trading_store.h"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace autopart {
namespace {
std::vector<SaleLine>
credit_lines(const std::vector<SaleLine>& invoice_lines, const std::vector<CreditSelection>& selections) {
    std::set<int> credited_lines;
    std::vector<SaleLine> lines;

    for (const auto& selection : selections) {
        if (selection.line < 1 || selection.line > static_cast<int>(invoice_lines.size()) ||
            !credited_lines.insert(selection.line).second) {
            throw std::runtime_error("Select each valid invoice line only once.");
        }
        lines.push_back(credit_line(invoice_lines[selection.line - 1], selection));
    }
    return lines;
}

Document draft_credit_note(const Document& invoice, const std::vector<CreditSelection>& selections) {
    auto credit_note = invoice;
    credit_note.type = "CREDIT";
    credit_note.source_invoice = invoice.number;
    credit_note.lines = credit_lines(invoice.lines, selections);
    credit_note.totals = {};

    for (const auto& line : credit_note.lines) {
        credit_note.totals.goods += line.net;
        credit_note.totals.tax += line.tax;
    }
    credit_note.totals.total = credit_note.totals.goods + credit_note.totals.tax;
    return credit_note;
}
}

std::string TradingStore::post_credit(
    const std::string& invoice_number,
    const std::vector<CreditSelection>& selections,
    const std::string& comments,
    const std::string& request_id
) {
    if (request_id.empty()) {
        throw std::runtime_error("A credit request identifier is required.");
    }

    Transaction transaction(database_);
    if (const auto posted = posted_document(request_id)) {
        transaction.commit();
        return *posted;
    }

    const auto invoice = document(invoice_number);
    if (invoice.type != "INVOICE") {
        throw std::runtime_error("Credits must refer to an invoice.");
    }
    if (selections.empty()) {
        throw std::runtime_error("Select at least one invoice line to credit.");
    }

    auto credit_note = draft_credit_note(invoice, selections);
    const auto applied = std::min(invoice.outstanding, -credit_note.totals.total);
    credit_note.number = next_number("CREDIT");
    credit_note.comments = comments;
    credit_note.date = today();
    credit_note.time = time_now();
    credit_note.outstanding = credit_note.totals.total + applied;
    credit_note.branch = branch_.code;

    insert_document(database_, credit_note, request_id);
    post_credit_lines(credit_note);
    settle_invoice(invoice.number, applied);
    insert_document_ledger_entry(database_, credit_note);
    transaction.commit();
    return credit_note.number;
}

void TradingStore::post_credit_lines(const Document& credit_note) {
    int position = 0;
    for (const auto& line : credit_note.lines) {
        insert_line(database_, credit_note.number, ++position, line);
        database_.run(
            "UPDATE lines SET credited=credited+? WHERE document=? AND line=?",
            line.quantity,
            credit_note.source_invoice,
            line.source_line
        );
        return_stock(credit_note.number, line);
    }
}

void TradingStore::return_stock(const std::string& credit_note, const SaleLine& line) {
    const auto& reason = find_credit_reason(line.reason);
    StockChange returned{
        .branch = branch_.code,
        .part = line.part,
        .type = "CRN",
        .document = credit_note,
        .quantity = line.quantity,
        .description = reason.description
    };

    if (reason.restock) {
        change_stock(returned);
        return;
    }

    returned.quantity = 0;
    returned.description += " (not returned to saleable stock)";
    record_movement(returned);
}
}
