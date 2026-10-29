#include "storage/database/transaction.h"
#include "storage/trading_store.h"

#include <algorithm>
#include <chrono>
#include <set>
#include <stdexcept>

namespace autopart {
namespace {
bool is_iso_date(const std::string& value) {
    if (value.size() != 10) {
        return false;
    }

    for (std::size_t index = 0; index < value.size(); ++index) {
        const bool is_separator = index == 4 || index == 7;
        const char character = value[index];
        if (is_separator ? character != '-' : (character < '0' || character > '9')) {
            return false;
        }
    }

    const std::chrono::year year{std::stoi(value.substr(0, 4))};
    const std::chrono::month month{static_cast<unsigned>(std::stoi(value.substr(5, 2)))};
    const std::chrono::day day{static_cast<unsigned>(std::stoi(value.substr(8, 2)))};
    return std::chrono::year_month_day{year, month, day}.ok();
}

bool is_open(const Order& order) {
    return order.status == "OPEN" || order.status == "PART";
}

void insert_order(Database& database, const Order& order) {
    database.run(
        "INSERT INTO orders VALUES (?,?,?,?,'OPEN',?,?,?,?,?,?,?)",
        order.number,
        order.kind,
        order.branch,
        order.source,
        order.reference,
        order.customer,
        order.operator_code,
        order.date,
        order.due_date,
        order.comments,
        order.request_id
    );
}
}

std::string TradingStore::place_order(const Order& request) {
    if (request.request_id.empty()) {
        throw std::runtime_error("An order request identifier is required.");
    }

    Transaction transaction(database_);
    const auto posted =
        database_.prepare("SELECT number FROM orders WHERE request_id=?", request.request_id).first_text();
    if (posted) {
        transaction.commit();
        return *posted;
    }

    auto order = check_order(request);
    order.branch = branch_.code;
    order.date = today();
    order.number = next_number(order.kind == "SUPPLIER" ? "PURCHASE" : "TRANSFER");
    insert_order(database_, order);

    std::set<std::string> ordered_parts;
    int position = 0;
    for (auto& line : order.lines) {
        const auto ordered = part(line.part);
        line.part = ordered.number;
        line.description = ordered.description;

        if (!ordered_parts.insert(line.part).second) {
            throw std::runtime_error(
                line.part + " is on the order twice. Combine the quantities on one line."
            );
        }
        add_order_line(order, ++position, line);
    }

    transaction.commit();
    return order.number;
}

Order TradingStore::check_order(Order order) {
    if (order.kind != "SUPPLIER" && order.kind != "BRANCH") {
        throw std::runtime_error("Order from a supplier or another branch.");
    }
    if (order.lines.empty()) {
        throw std::runtime_error("Add at least one part to the order.");
    }
    if (order.operator_code.empty()) {
        throw std::runtime_error("Enter an operator code.");
    }
    find_operator(order.operator_code);

    if (!order.due_date.empty() && !is_iso_date(order.due_date)) {
        throw std::runtime_error("Enter the due date as YYYY-MM-DD, or leave it blank.");
    }
    if (!order.customer.empty()) {
        order.customer = customer(order.customer).code;
    }
    if (order.reference.size() > 40 || order.comments.size() > 400) {
        throw std::runtime_error("Keep the reference to 40 and the comments to 400 characters.");
    }

    if (order.kind == "SUPPLIER") {
        const auto source = supplier(order.source);
        order.source = source.code;
        order.source_name = source.name;
        return order;
    }

    const auto source = find_branch(order.source);
    if (!source) {
        throw std::runtime_error("Choose the branch to order from.");
    }
    if (source->code == branch_.code) {
        throw std::runtime_error("A branch order must come from another branch.");
    }
    order.source = source->code;
    order.source_name = source->name;
    return order;
}

void TradingStore::add_order_line(const Order& order, int position, const OrderLine& line) {
    if (line.quantity < 1 || line.quantity > 100000) {
        throw std::runtime_error("Order between 1 and 100,000 of " + line.part + ".");
    }
    if (line.unit_cost < 0 || line.unit_cost > 1000000000) {
        throw std::runtime_error("The cost of " + line.part + " is outside the supported range.");
    }

    const bool is_from_supplier = order.kind == "SUPPLIER";
    if (!is_from_supplier) {
        check_branch_can_spare(order.source, line);
    }

    database_.run(
        "INSERT INTO order_lines VALUES (?,?,?,?,?,0,?)",
        order.number,
        position,
        line.part,
        line.description,
        line.quantity,
        is_from_supplier ? line.unit_cost : 0
    );
    record_movement(
        {.branch = branch_.code,
         .part = line.part,
         .type = "PORD",
         .document = order.number,
         .quantity = line.quantity,
         .description = (is_from_supplier ? "Ordered from " : "Ordered from branch ") + order.source_name}
    );
}

void TradingStore::check_branch_can_spare(const std::string& source, const OrderLine& line) {
    const auto spare_count =
        database_
            .prepare(
                R"SQL(SELECT COALESCE((SELECT stock FROM branch_stock WHERE branch=?1 AND part=?2),0)
                - COALESCE((SELECT SUM(l.quantity-l.received) FROM order_lines l JOIN orders o ON o.number=l.order_number
                  WHERE o.kind='BRANCH' AND o.source=?1 AND o.status IN ('OPEN','PART') AND l.part=?2),0))SQL",
                source,
                line.part
            )
            .first_integer();

    if (spare_count < line.quantity) {
        throw std::runtime_error(
            source + " can spare " + std::to_string(std::max<std::int64_t>(0, spare_count)) + " of " +
            line.part + "."
        );
    }
}

void TradingStore::receive_order(const std::string& number, const std::vector<Receipt>& receipts) {
    Transaction transaction(database_);
    const auto order = this->order(number);
    if (order.branch != branch_.code) {
        throw std::runtime_error(
            "Receive this order at " + order.branch + ", the branch it was ordered into."
        );
    }
    if (!is_open(order)) {
        throw std::runtime_error("This order is " + order.status + " and has nothing left to receive.");
    }

    std::set<int> received_lines;
    for (const auto& receipt : receipts) {
        if (receipt.quantity == 0) {
            continue;
        }
        if (receipt.line < 1 || receipt.line > static_cast<int>(order.lines.size()) ||
            !received_lines.insert(receipt.line).second) {
            throw std::runtime_error("Receive each order line once.");
        }
        receive_line(order, receipt);
    }

    if (received_lines.empty()) {
        throw std::runtime_error("Enter the quantity received on at least one line.");
    }

    database_.run(
        R"SQL(UPDATE orders SET status=CASE WHEN (SELECT SUM(quantity-received) FROM order_lines
        WHERE order_number=?1)=0 THEN 'RECEIVED' ELSE 'PART' END WHERE number=?1)SQL",
        number
    );
    transaction.commit();
}

void TradingStore::receive_line(const Order& order, const Receipt& receipt) {
    const auto& line = order.lines[receipt.line - 1];
    const int due_count = line.quantity - line.received;
    if (receipt.quantity < 0 || receipt.quantity > due_count) {
        throw std::runtime_error(
            "Receive between 0 and " + std::to_string(due_count) + " of " + line.part + "."
        );
    }

    const bool is_from_supplier = order.kind == "SUPPLIER";
    if (!is_from_supplier) {
        take_from_supplying_branch(order, line.part, receipt.quantity);
    }

    change_stock(
        {.branch = branch_.code,
         .part = line.part,
         .type = is_from_supplier ? "REC" : "TRI",
         .document = order.number,
         .quantity = receipt.quantity,
         .description = (is_from_supplier ? "Received from " : "Transfer from ") + order.source_name}
    );
    record_movement(
        {.branch = branch_.code,
         .part = line.part,
         .type = "PORD",
         .document = order.number,
         .quantity = -receipt.quantity,
         .description = "Order received"}
    );
    database_.run(
        "UPDATE order_lines SET received=received+? WHERE order_number=? AND line=?",
        receipt.quantity,
        order.number,
        receipt.line
    );
}

void TradingStore::take_from_supplying_branch(const Order& order, const std::string& part, int quantity) {
    const auto held_count =
        database_.prepare("SELECT stock FROM branch_stock WHERE branch=? AND part=?", order.source, part)
            .first_integer();
    if (held_count < quantity) {
        throw std::runtime_error(
            order.source + " now holds " + std::to_string(held_count) + " of " + part +
            ". Receive what it can send."
        );
    }

    change_stock(
        {.branch = order.source,
         .part = part,
         .type = "TRO",
         .document = order.number,
         .quantity = -quantity,
         .description = "Transfer to " + branch_.code + " " + branch_.name}
    );
}

void TradingStore::cancel_order(const std::string& number) {
    Transaction transaction(database_);
    const auto order = this->order(number);
    if (order.branch != branch_.code) {
        throw std::runtime_error("Cancel this order at " + order.branch + ", the branch that placed it.");
    }
    if (!is_open(order)) {
        throw std::runtime_error("This order is already " + order.status + ".");
    }

    for (const auto& line : order.lines) {
        if (line.quantity == line.received) {
            continue;
        }
        record_movement(
            {.branch = branch_.code,
             .part = line.part,
             .type = "PORD",
             .document = order.number,
             .quantity = line.received - line.quantity,
             .description = "Order cancelled"}
        );
    }

    database_.run("UPDATE orders SET status='CANCELLED' WHERE number=?", number);
    transaction.commit();
}
}
