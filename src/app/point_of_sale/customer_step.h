#pragma once

#include "point_of_sale/order_fields.h"
#include "point_of_sale/sale_step.h"

#include <functional>
#include <string>

class QHBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class CustomerStep : public SaleStep {
public:
    CustomerStep(
        QWidget* parent,
        TradingStore& store,
        SaleDraft& draft,
        const std::string& last_invoice,
        std::function<void()> customer_changed
    );

    void capture() override;
    void focus_entry() override;
    void search() override;
    void show_operator() override;

private:
    TradingStore& store_;
    SaleDraft& draft_;
    std::function<void()> customer_changed_;
    OrderFields order_fields_;
    QLineEdit* operator_ = nullptr;
    QLineEdit* customer_ = nullptr;

    void build_sale(QHBoxLayout* columns, const Customer& customer);
    void build_account(QHBoxLayout* columns, const Customer& customer, const std::string& last_invoice);
    void build_notes(const Customer& customer);
    void enter_operator();
    void enter_customer();
    void set_operator(const std::string& code);
};
}
