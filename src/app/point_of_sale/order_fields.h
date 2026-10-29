#pragma once

#include "sales/sale.h"

class QComboBox;
class QFormLayout;
class QLineEdit;
class QPlainTextEdit;
class QWidget;

namespace autopart::app {
class OrderFields {
public:
    explicit OrderFields(SaleDraft& draft) : draft_(draft) {}

    void add_order_and_delivery(QFormLayout* form);
    QPlainTextEdit* add_comments(QWidget* parent);
    void capture();

    QLineEdit* order_number() const { return order_number_; }

private:
    SaleDraft& draft_;
    QLineEdit* order_number_ = nullptr;
    QComboBox* delivery_ = nullptr;
    QPlainTextEdit* comments_ = nullptr;
};
}
