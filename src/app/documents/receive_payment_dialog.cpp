#include "documents/receive_payment_dialog.h"
#include "screens.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/combo.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/label.h"
#include "style/page_layout.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

namespace autopart::app {
ReceivePaymentDialog::ReceivePaymentDialog(QWidget* owner, TradingStore& store, const Document& document)
    : Window(owner, "Receive payment", 600, 450), store_(store), invoice_number_(document.number) {
    auto* page = body();
    auto* layout = page_layout(page);
    const std::string outstanding = money(document.outstanding);

    page_description(layout, to_qstring("Invoice " + document.number + "  |  " + document.customer.name));
    layout->addWidget(label(page, to_qstring("Outstanding: " + outstanding + " USD"), "value"));

    amount_ = input(page, to_qstring(outstanding));
    method_ = combo(page, {"Cash", "Cheque"});
    layout->addWidget(form_field(page, "Amount (USD)", amount_));
    layout->addWidget(form_field(page, "Payment method", method_));
    layout->addStretch();

    confirm_actions(layout, this, "Post payment  F2", [this] { post_payment(); });
    focus_field(amount_);
}

void ReceivePaymentDialog::post_payment() {
    store_.receive_payment(
        invoice_number_,
        parse_money(trimmed_string(amount_->text())),
        trimmed_string(method_->currentText()),
        request_id_
    );
    accept();
}

bool receive_payment(QWidget* owner, TradingStore& store, const Document& document) {
    ReceivePaymentDialog dialog(owner, store, document);
    return dialog.exec() == QDialog::Accepted;
}
}
