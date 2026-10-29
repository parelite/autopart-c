#include "storage/demo/trading_season.h"
#include "storage/demo/vocabulary.h"

#include <algorithm>
#include <format>

namespace autopart::demo {
TradingSeason::TradingSeason(DemoCompany& company)
    : company_(company), dice_(company.dice), last_day_(last_trading_day()) {}

void TradingSeason::trade() {
    load_invoice_numbers();

    const auto first_day = opening_day() + std::chrono::days{1};
    const auto season_length = last_day_ - first_day;

    for (int sale_index = 0; sale_index < 2400; ++sale_index) {
        Day day = first_day + season_length * sale_index / 2400;
        if (std::chrono::weekday{day} == std::chrono::Sunday) {
            day += std::chrono::days{1};
        }
        settle_payments_until(format_day(day));
        sell(day);
    }

    settle_payments_until("9999-12-31");
    save_invoice_numbers();
}

void TradingSeason::sell(Day day) {
    const int branch_count = static_cast<int>(company_.branch_codes.size());
    const int branch_index = dice_.chance(40) ? 0 : dice_.below(branch_count);
    auto& customer = pick_customer();
    const bool is_account = customer.record.account_type == "ACCOUNT";

    const auto basket = fill_basket(branch_index, is_account);
    if (basket.lines.empty()) {
        return;
    }

    auto invoice = draft_invoice(day, branch_index, customer.record);
    invoice.totals = total_lines(basket.lines);

    std::string counter_method;
    if (is_account) {
        invoice.outstanding = schedule_payment(day, invoice);
        customer.outstanding += invoice.outstanding;
    } else {
        counter_method = draw_counter_method();
    }

    invoice.operator_code = dice_.pick(operator_codes);
    insert_document(company_.database, invoice, "demo-" + invoice.number);
    issue_stock(invoice, branch_index, basket);
    insert_document_ledger_entry(company_.database, invoice);

    if (is_account) {
        return;
    }
    insert_payment(
        company_.database,
        {invoice.number,
         invoice.customer.code,
         invoice.date,
         {counter_method, invoice.totals.total, counter_method == "Cash" ? "" : "Demo terminal"}}
    );
}

DemoCustomer& TradingSeason::pick_customer() {
    const int customer_count = static_cast<int>(company_.customers.size());
    const int regular_count = std::min(600, customer_count);
    return company_.customers[dice_.below(dice_.chance(60) ? regular_count : customer_count)];
}

TradingSeason::Basket TradingSeason::fill_basket(int branch_index, bool is_account) {
    Basket basket;
    const int wanted_count = dice_.between(1, 4);

    for (int attempt = 0; attempt < 12 && std::ssize(basket.lines) < wanted_count; ++attempt) {
        auto& part = company_.parts[dice_.below(static_cast<int>(company_.parts.size()))];
        const auto& holding = part.holdings[branch_index];
        if (holding.stock < 1 || std::ranges::find(basket.parts, &part) != basket.parts.end()) {
            continue;
        }

        SaleLine line;
        line.part = part.number;
        line.description = part.description;
        line.location = holding.location;
        line.quantity = dice_.between(1, std::min(part.largest_purchase, holding.stock));
        line.unit_price = part.price;
        line.tax_basis_points = 350;
        if (is_account && dice_.chance(25)) {
            line.discount_basis_points = dice_.chance(50) ? 500 : 1000;
        }

        basket.lines.push_back(price_line(line));
        basket.parts.push_back(&part);
    }
    return basket;
}

Document TradingSeason::draft_invoice(Day day, int branch_index, const Customer& customer) {
    const auto& branch_code = company_.branch_codes[branch_index];

    Document invoice;
    invoice.number = std::format(
        "{}IN{:06}", branch_code.substr(branch_code.size() - 2), next_invoice_numbers_[branch_index]++
    );
    invoice.type = "INVOICE";
    invoice.customer = customer;
    invoice.branch = branch_code;

    if (customer.account_type == "ACCOUNT" && dice_.chance(60)) {
        invoice.order_reference = std::format("PO-{}", dice_.between(10000, 99999));
    }
    invoice.delivery = dice_.chance(80) ? "CPU - Customer Pick Up" : "DEL - Delivery";
    invoice.date = format_day(day);
    invoice.time = std::format("{:%T}", std::chrono::seconds{dice_.between(8 * 3600, 17 * 3600 + 1799)});
    return invoice;
}

void TradingSeason::issue_stock(const Document& invoice, int branch_index, const Basket& basket) {
    for (std::size_t line_index = 0; line_index < basket.lines.size(); ++line_index) {
        const auto& line = basket.lines[line_index];
        insert_line(company_.database, invoice.number, static_cast<int>(line_index) + 1, line);

        auto& stock = basket.parts[line_index]->holdings[branch_index].stock;
        stock -= line.quantity;
        company_.movements.write(
            invoice.branch,
            line.part,
            {.date = invoice.date,
             .type = "ISS",
             .document = invoice.number,
             .description = invoice.customer.name,
             .quantity = -line.quantity,
             .balance = stock}
        );
    }
}

std::string TradingSeason::draw_counter_method() {
    const int roll = dice_.below(100);
    if (roll < 55) {
        return "Cash";
    }
    return roll < 95 ? "Card (simulated)" : "Klipboard Money (simulated)";
}

Money TradingSeason::schedule_payment(Day day, const Document& invoice) {
    if (!dice_.chance(70)) {
        return invoice.totals.total;
    }

    const Day payment_day = day + std::chrono::days{dice_.between(7, 45)};
    if (payment_day > last_day_) {
        return invoice.totals.total;
    }

    const std::string method = dice_.chance(60) ? "Cheque" : "Cash";
    pending_payments_.push(
        {invoice.number,
         invoice.customer.code,
         format_day(payment_day),
         {method, invoice.totals.total, "Remittance"}}
    );
    return 0;
}

void TradingSeason::settle_payments_until(const std::string& date) {
    while (!pending_payments_.empty() && pending_payments_.top().date <= date) {
        insert_payment(company_.database, pending_payments_.top());
        pending_payments_.pop();
    }
}

void TradingSeason::load_invoice_numbers() {
    for (const auto& branch_code : company_.branch_codes) {
        const auto next_number =
            company_.database
                .prepare("SELECT next FROM sequences WHERE branch=? AND type='INVOICE'", branch_code)
                .first_integer();
        next_invoice_numbers_.push_back(std::max<std::int64_t>(next_number, 1));
    }
}

void TradingSeason::save_invoice_numbers() {
    for (std::size_t branch_index = 0; branch_index < company_.branch_codes.size(); ++branch_index) {
        company_.database.run(
            "INSERT INTO sequences VALUES (?,'INVOICE',?) ON CONFLICT(branch,type) DO UPDATE SET "
            "next=excluded.next",
            company_.branch_codes[branch_index],
            next_invoice_numbers_[branch_index]
        );
    }
}
}
