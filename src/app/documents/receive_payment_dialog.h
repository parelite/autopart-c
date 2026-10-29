#pragma once

#include "sales/sale.h"
#include "style/window.h"

class QComboBox;
class QLineEdit;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class ReceivePaymentDialog : public Window {
public:
    ReceivePaymentDialog(QWidget* owner, TradingStore& store, const Document& document);

private:
    TradingStore& store_;
    std::string invoice_number_;
    std::string request_id_ = request_key();
    QLineEdit* amount_;
    QComboBox* method_;

    void post_payment();
};
}
