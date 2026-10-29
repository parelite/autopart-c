#pragma once

#include "sales/sale.h"
#include "storage/database/database.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace autopart {
class TradingStore {
public:
    explicit TradingStore(const std::filesystem::path& path, bool seed_demo = true);

    bool is_demo();

    const Branch& branch() const { return branch_; }

    std::vector<Branch> branches();
    void set_branch(const std::string& code);

    std::vector<Operator> operators(const std::string& search = "");
    Operator find_operator(const std::string& code);
    void set_operator_pin(const std::string& code, const std::string& pin_hash);

    std::vector<Customer> customers(const std::string& search = "", int limit = 0);
    Customer customer(const std::string& code);
    void save_customer(const Customer& customer);
    std::vector<LedgerEntry> ledger(const std::string& customer);
    Money account_balance(const std::string& customer);

    std::vector<Part> parts(const std::string& search = "", int limit = 0);
    Part part(const std::string& number);
    std::optional<std::string> adjacent_part(const std::string& number, int direction);
    void save_part(const Part& part);

    std::vector<BranchStock> branch_stocks(const std::string& part);
    std::vector<Movement> movements(const std::string& part);
    void adjust_stock(const std::string& part, int change, const std::string& reason);

    std::vector<DocumentSummary>
    documents(const std::string& search = "", const std::string& customer = "", int limit = 0);
    std::vector<DocumentSummary> documents_today();
    Document document(const std::string& number);
    // Steps through a newest-first list, so a positive direction finds the older document.
    std::optional<std::string> adjacent_document(const std::string& number, int direction);
    std::optional<LastSale> last_sale(const std::string& customer, const std::string& part);
    std::vector<CardPayment> card_payments(int limit = 0);

    std::string post_sale(const SaleDraft& draft, const std::vector<Tender>& tenders);
    void receive_payment(
        const std::string& invoice, Money amount, const std::string& method, const std::string& request_id
    );
    std::string post_credit(
        const std::string& invoice,
        const std::vector<CreditSelection>& selections,
        const std::string& comments,
        const std::string& request_id
    );

    std::vector<DraftSummary> drafts(const std::string& kind);
    std::string save_draft(const SaleDraft& draft, const std::string& kind);
    SaleDraft load_draft(const std::string& id);

    std::vector<Supplier> suppliers(const std::string& search = "", int limit = 0);
    Supplier supplier(const std::string& code);
    void save_supplier(const Supplier& supplier);

    std::vector<OrderSummary> orders(
        const std::string& search = "",
        bool incoming = true,
        bool open_only = false,
        const std::string& customer = "",
        int limit = 0
    );
    Order order(const std::string& number);
    Money last_cost(const std::string& part);
    std::string place_order(const Order& order);
    void receive_order(const std::string& number, const std::vector<Receipt>& receipts);
    void cancel_order(const std::string& number);

private:
    struct StockChange {
        std::string branch;
        std::string part;
        std::string type;
        std::string document;
        int quantity = 0;
        std::string description;
    };

    std::optional<Branch> find_branch(const std::string& code);
    std::string next_number(const std::string& type);

    void change_stock(const StockChange& change);
    void record_movement(const StockChange& change);

    std::optional<std::string> posted_document(const std::string& request_id);
    void settle_invoice(const std::string& invoice, Money amount);

    void check_sale(const SaleDraft& draft);
    void check_payment_terms(const Customer& customer, Money outstanding);
    SaleLine issue_line(const Document& invoice, SaleLine line);
    void post_tenders(const Document& invoice, const std::vector<Tender>& tenders);
    void delete_draft(const std::string& id);

    void post_credit_lines(const Document& credit_note);
    void return_stock(const std::string& credit_note, const SaleLine& line);

    Order check_order(Order order);
    void check_branch_can_spare(const std::string& source, const OrderLine& line);
    void add_order_line(const Order& order, int position, const OrderLine& line);
    void receive_line(const Order& order, const Receipt& receipt);
    void take_from_supplying_branch(const Order& order, const std::string& part, int quantity);

    Database database_;
    Branch branch_;
};
}
