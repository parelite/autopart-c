#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <optional>
#include <string>
#include <vector>

class QLabel;
class QLineEdit;
class QTableWidget;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class PaymentDialog : public Window {
public:
    PaymentDialog(QWidget* owner, TradingStore& store, const SaleDraft& draft);

    const std::optional<std::string>& document_number() const { return document_number_; }

private:
    enum class Method { cash, cheque, card };

    TradingStore& store_;
    const SaleDraft& draft_;
    Money remaining_;
    std::vector<Tender> tenders_;
    std::optional<std::string> document_number_;
    QLabel* balance_ = nullptr;
    QLineEdit* amount_ = nullptr;
    QTableWidget* applied_payments_ = nullptr;

    void build_amounts(QVBoxLayout* layout);
    void build_methods(QVBoxLayout* layout);
    void build_applied_payments(QVBoxLayout* layout);
    void build_actions(QVBoxLayout* layout, bool can_post_on_account);
    void take(Method method);
    std::optional<Tender> confirm_tender(Method method, Money amount);
    void show_remaining();
    void post(const std::vector<Tender>& tenders);
};
}
