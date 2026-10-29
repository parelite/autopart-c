#include "storage/database/word_search.h"
#include "storage/trading_store.h"

namespace autopart {
namespace {
const std::string select_summaries =
    "SELECT number,type,customer,date,order_ref,total,outstanding,branch FROM documents";

DocumentSummary read_summary(const Statement& row) {
    DocumentSummary summary;
    row.read_into(
        summary.number,
        summary.type,
        summary.customer,
        summary.date,
        summary.order_reference,
        summary.total,
        summary.outstanding,
        summary.branch
    );
    return summary;
}

SaleLine read_line(const Statement& row) {
    SaleLine line;
    row.read_into(
        line.part,
        line.description,
        line.location,
        line.quantity,
        line.unit_price,
        line.discount_basis_points,
        line.tax_basis_points,
        line.net,
        line.tax,
        line.credited_quantity,
        line.reason,
        line.source_line
    );
    return line;
}

Tender read_tender(const Statement& row) {
    return {row.text(0), row.integer(1), row.text(2)};
}

CardPayment read_card_payment(const Statement& row) {
    return {row.text(0), row.text(1), row.text(2), row.integer(3)};
}

void read_header(const Statement& row, Document& document) {
    row.read_into(
        document.customer.code,
        document.customer.name,
        document.customer.address,
        document.customer.city,
        document.customer.postcode,
        document.customer.state,
        document.number,
        document.type,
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
        document.branch
    );
}
}

std::vector<DocumentSummary>
TradingStore::documents(const std::string& search, const std::string& customer, int limit) {
    const WordSearch words(
        search,
        "number LIKE {word} OR customer LIKE {word} OR name LIKE {word} OR order_ref LIKE {word} OR date "
        "LIKE {word} OR branch LIKE {word}",
        2
    );

    auto query = database_.prepare(
        select_summaries + " WHERE (?1='' OR customer=?1)" + words.filter() +
            " ORDER BY date DESC,number DESC" + words.limit(),
        customer
    );
    words.bind(query, limit);
    return query.read_all(read_summary);
}

std::vector<DocumentSummary> TradingStore::documents_today() {
    return database_
        .prepare(select_summaries + " WHERE branch=? AND date=? ORDER BY number", branch_.code, today())
        .read_all(read_summary);
}

Document TradingStore::document(const std::string& number) {
    auto query = database_.prepare(
        "SELECT customer,name,address,city,postcode,state,number,type,operator,order_ref,delivery,comments,"
        "date,time,source_invoice,goods,tax,total,outstanding,branch FROM documents WHERE number=?",
        number
    );
    query.require_row("Document not found. Use Search to select an invoice or credit note.");

    Document document;
    document.customer = customer(query.text(0));
    read_header(query, document);

    document.lines =
        database_
            .prepare(
                "SELECT part,description,location,quantity,unit_price,discount_bp,tax_bp,net,tax,credited,"
                "reason,source_line FROM lines WHERE document=? ORDER BY line",
                number
            )
            .read_all(read_line);
    document.tenders =
        database_.prepare("SELECT method,amount,reference FROM tenders WHERE document=? ORDER BY id", number)
            .read_all(read_tender);
    return document;
}

std::optional<std::string> TradingStore::adjacent_document(const std::string& number, int direction) {
    return database_
        .prepare(
            direction > 0 ? "SELECT number FROM documents WHERE (date,number) < (SELECT date,number FROM "
                            "documents WHERE number=?) ORDER BY date DESC,number DESC LIMIT 1"
                          : "SELECT number FROM documents WHERE (date,number) > (SELECT date,number FROM "
                            "documents WHERE number=?) ORDER BY date,number LIMIT 1",
            number
        )
        .first_text();
}

std::optional<LastSale> TradingStore::last_sale(const std::string& customer, const std::string& part) {
    auto query = database_.prepare(
        "SELECT d.date,d.number,l.quantity,l.unit_price FROM lines l JOIN documents d ON d.number=l.document "
        "WHERE d.customer=? AND d.type='INVOICE' AND l.part=? ORDER BY d.date DESC,d.number DESC LIMIT 1",
        customer,
        part
    );
    if (!query.step()) {
        return {};
    }

    LastSale sale;
    query.read_into(sale.date, sale.document, sale.quantity, sale.unit_price);
    return sale;
}

std::vector<CardPayment> TradingStore::card_payments(int limit) {
    return database_
        .prepare(
            "SELECT d.number,d.date,t.method,t.amount FROM tenders t JOIN documents d ON d.number=t.document "
            "WHERE t.method LIKE '%Klipboard%' OR t.method LIKE '%Pay by link%' OR t.method LIKE 'Card%' "
            "ORDER BY d.date DESC,d.number DESC,t.id LIMIT ?",
            limit > 0 ? limit : -1
        )
        .read_all(read_card_payment);
}

std::optional<std::string> TradingStore::posted_document(const std::string& request_id) {
    return database_.prepare("SELECT number FROM documents WHERE request_id=?", request_id).first_text();
}
}
