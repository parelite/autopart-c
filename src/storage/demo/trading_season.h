#pragma once

#include "sales/document.h"
#include "storage/demo/calendar.h"
#include "storage/demo/demo_company.h"
#include "storage/document_records.h"

#include <queue>
#include <string>
#include <vector>

namespace autopart::demo {
class TradingSeason {
public:
    explicit TradingSeason(DemoCompany& company);

    void trade();

private:
    struct Basket {
        std::vector<SaleLine> lines;
        std::vector<DemoPart*> parts;
    };

    struct PaysLater {
        bool operator()(const Payment& left, const Payment& right) const { return left.date > right.date; }
    };

    void sell(Day day);
    DemoCustomer& pick_customer();
    Basket fill_basket(int branch_index, bool is_account);
    Document draft_invoice(Day day, int branch_index, const Customer& customer);
    void issue_stock(const Document& invoice, int branch_index, const Basket& basket);

    std::string draw_counter_method();
    Money schedule_payment(Day day, const Document& invoice);
    void settle_payments_until(const std::string& date);

    void load_invoice_numbers();
    void save_invoice_numbers();

    DemoCompany& company_;
    Dice& dice_;
    Day last_day_;
    std::vector<std::int64_t> next_invoice_numbers_;
    std::priority_queue<Payment, std::vector<Payment>, PaysLater> pending_payments_;
};
}
