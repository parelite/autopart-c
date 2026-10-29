#include "storage/database/word_search.h"
#include "storage/trading_store.h"

namespace autopart {
namespace {
const std::string order_sources =
    " FROM orders o LEFT JOIN suppliers s ON o.kind='SUPPLIER' AND s.code=o.source LEFT JOIN branches b ON "
    "o.kind='BRANCH' AND b.code=o.source ";

OrderLine read_order_line(const Statement& row) {
    OrderLine line;
    row.read_into(line.part, line.description, line.quantity, line.received, line.unit_cost);
    return line;
}

OrderSummary read_order_summary(const Statement& row) {
    OrderSummary summary;
    row.read_into(
        summary.number,
        summary.kind,
        summary.branch,
        summary.source,
        summary.source_name,
        summary.status,
        summary.date,
        summary.due_date,
        summary.reference,
        summary.customer,
        summary.lines,
        summary.outstanding,
        summary.value
    );
    return summary;
}
}

std::vector<OrderSummary> TradingStore::orders(
    const std::string& search, bool incoming, bool open_only, const std::string& customer, int limit
) {
    const WordSearch words(
        search,
        "o.number LIKE {word} OR o.source LIKE {word} OR COALESCE(s.name,b.name,'') LIKE {word} OR "
        "o.reference LIKE {word} OR o.customer LIKE {word} OR o.status LIKE {word} OR EXISTS (SELECT 1 FROM "
        "order_lines WHERE order_number=o.number AND part LIKE {word})",
        3
    );

    const std::string sql =
        R"SQL(SELECT o.number,o.kind,o.branch,o.source,COALESCE(s.name,b.name,''),o.status,o.date,o.due_date,o.reference,o.customer,
        (SELECT COUNT(*) FROM order_lines WHERE order_number=o.number),
        (SELECT COALESCE(SUM(quantity-received),0) FROM order_lines WHERE order_number=o.number),
        (SELECT COALESCE(SUM(quantity*unit_cost),0) FROM order_lines WHERE order_number=o.number))SQL" +
        order_sources + (incoming ? "WHERE o.branch=?1" : "WHERE o.kind='BRANCH' AND o.source=?1") +
        (open_only ? " AND o.status IN ('OPEN','PART')" : "") + " AND (?2='' OR o.customer=?2)" +
        words.filter() + " ORDER BY o.date DESC,o.number DESC" + words.limit();

    auto query = database_.prepare(sql, branch_.code, customer);
    words.bind(query, limit);
    return query.read_all(read_order_summary);
}

Order TradingStore::order(const std::string& number) {
    auto query = database_.prepare(
        "SELECT o.number,o.kind,o.branch,o.source,COALESCE(s.name,b.name,''),o.status,o.reference,o.customer,"
        "o.operator,o.date,o.due_date,o.comments,o.request_id" +
            order_sources + "WHERE o.number=?",
        number
    );
    query.require_row("Order not found. Choose an order from the list.");

    Order order;
    query.read_into(
        order.number,
        order.kind,
        order.branch,
        order.source,
        order.source_name,
        order.status,
        order.reference,
        order.customer,
        order.operator_code,
        order.date,
        order.due_date,
        order.comments,
        order.request_id
    );
    order.lines = database_
                      .prepare(
                          "SELECT part,description,quantity,received,unit_cost FROM order_lines WHERE "
                          "order_number=? ORDER BY line",
                          number
                      )
                      .read_all(read_order_line);
    return order;
}

Money TradingStore::last_cost(const std::string& part) {
    return database_
        .prepare(
            R"SQL(SELECT l.unit_cost FROM order_lines l JOIN orders o ON o.number=l.order_number
        WHERE o.kind='SUPPLIER' AND l.part=? AND l.unit_cost>0 ORDER BY o.date DESC,o.number DESC LIMIT 1)SQL",
            part
        )
        .first_integer();
}
}
