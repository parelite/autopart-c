#include "point_of_sale/order_fields.h"
#include "point_of_sale/form_row.h"
#include "style/combo.h"
#include "style/input.h"
#include "style/text_area.h"
#include "style/text_conversion.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>

namespace autopart::app {
void OrderFields::add_order_and_delivery(QFormLayout* form) {
    auto* parent = form->parentWidget();
    const int delivery_index = draft_.delivery.starts_with("DEL") ? 1 : 0;

    order_number_ = input(parent, to_qstring(draft_.order_reference));
    delivery_ = combo(parent, {"CPU - Customer Pick Up", "DEL - Delivery"}, delivery_index);

    form_row(form, "Order number", order_number_);
    form_row(form, "Delivery method", delivery_);
}

QPlainTextEdit* OrderFields::add_comments(QWidget* parent) {
    comments_ = text_area(parent, to_qstring(draft_.comments));
    return comments_;
}

void OrderFields::capture() {
    draft_.order_reference = trimmed_string(order_number_->text());
    draft_.delivery = trimmed_string(delivery_->currentText());
    draft_.comments = comments_->toPlainText().toStdString();
}
}
