#include "point_of_sale/card_dialog.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/combo.h"
#include "style/form_field.h"
#include "style/label.h"
#include "style/page_layout.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace autopart::app {
CardDialog::CardDialog(QWidget* owner, Money amount) : Window(owner, "Card payment simulator", 660, 470) {
    auto* page = body();
    auto* layout = page_layout(page);
    page_description(layout, "Test an approval or decline before returning to the sale.");
    layout->addWidget(label(
        page, "Simulation only. No payment is sent or collected, and no payment link is sent.", "notice"
    ));
    layout->addWidget(label(page, to_qstring(money(amount) + " USD"), "total"));

    auto* methods = combo(page, {"Demo card terminal", "Pay by link (simulated)"});
    layout->addWidget(form_field(page, "Simulation method", methods));
    connect(methods, &QComboBox::currentIndexChanged, this, &CardDialog::choose_method);
    choose_method(methods->currentIndex());

    status_ = label(page, "Ready to simulate a payment.", "hint");
    layout->addWidget(status_);
    layout->addStretch();

    auto* actions = action_bar(layout);
    actions->addWidget(button(page, "Cancel", [this] { reject(); }));
    actions->addStretch();
    actions->addWidget(button(page, "Simulate decline", [this] { decline(); }));
    actions->addWidget(shortcut_button(page, "Approve simulation  F2", [this] { accept(); }, "primary"));
}

void CardDialog::choose_method(int index) {
    method_ = index == 0 ? "Klipboard Money (simulated)" : "Pay by link (simulated)";
}

void CardDialog::decline() {
    status_->setText("Payment declined. Nothing was recorded. Retry, or cancel to choose another method.");
}
}
