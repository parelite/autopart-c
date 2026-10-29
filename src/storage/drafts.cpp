#include "storage/database/transaction.h"
#include "storage/trading_store.h"

#include <stdexcept>

namespace autopart {
namespace {
DraftSummary read_draft_summary(const Statement& row) {
    DraftSummary summary;
    row.read_into(summary.id, summary.kind, summary.customer, summary.date, summary.total);
    return summary;
}

SaleLine read_draft_line(const Statement& row) {
    SaleLine line;
    row.read_into(
        line.part,
        line.description,
        line.location,
        line.quantity,
        line.unit_price,
        line.discount_basis_points,
        line.tax_basis_points
    );
    return price_line(line);
}

void insert_draft_line(Database& database, const std::string& draft_id, int position, const SaleLine& line) {
    database.run(
        "INSERT INTO draft_lines VALUES (?,?,?,?,?,?,?,?,?)",
        draft_id,
        position,
        line.part,
        line.description,
        line.location,
        line.quantity,
        line.unit_price,
        line.discount_basis_points,
        line.tax_basis_points
    );
}
}

std::vector<DraftSummary> TradingStore::drafts(const std::string& kind) {
    return database_
        .prepare(
            "SELECT id,kind,customer,date,total FROM drafts WHERE kind=? AND branch=? ORDER BY id DESC",
            kind,
            branch_.code
        )
        .read_all(read_draft_summary);
}

std::string TradingStore::save_draft(const SaleDraft& draft, const std::string& kind) {
    if (kind != "QUOTE" && kind != "SUSPEND") {
        throw std::runtime_error("Unknown draft type.");
    }
    if (draft.lines.empty()) {
        throw std::runtime_error("Add a part before saving this transaction.");
    }

    find_operator(draft.operator_code);
    const auto customer_code = customer(draft.customer).code;
    const auto totals = total_lines(draft.lines);

    Transaction transaction(database_);
    const auto id = next_number(kind);
    database_.run(
        "INSERT INTO drafts VALUES (?,?,?,?,?,?,?,?,?,?)",
        id,
        kind,
        customer_code,
        draft.operator_code,
        draft.order_reference,
        draft.delivery,
        draft.comments,
        today(),
        totals.total,
        branch_.code
    );

    int position = 0;
    for (const auto& line : draft.lines) {
        insert_draft_line(database_, id, ++position, line);
    }

    delete_draft(draft.recovered_draft);
    transaction.commit();
    return id;
}

SaleDraft TradingStore::load_draft(const std::string& id) {
    auto query =
        database_.prepare("SELECT customer,operator,order_ref,delivery,comments FROM drafts WHERE id=?", id);
    query.require_row("Saved transaction no longer exists.");

    SaleDraft draft;
    query.read_into(
        draft.customer, draft.operator_code, draft.order_reference, draft.delivery, draft.comments
    );
    draft.recovered_draft = id;
    draft.request_id = request_key();
    draft.lines = database_
                      .prepare(
                          "SELECT part,description,location,quantity,unit_price,discount_bp,tax_bp FROM "
                          "draft_lines WHERE draft=? ORDER BY line",
                          id
                      )
                      .read_all(read_draft_line);
    return draft;
}

void TradingStore::delete_draft(const std::string& id) {
    database_.run("DELETE FROM drafts WHERE id=?", id);
}
}
