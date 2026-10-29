#include "point_of_sale/end_step.h"
#include "point_of_sale/form_row.h"
#include "style/label.h"
#include "style/section.h"
#include "style/text_conversion.h"

#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace autopart::app {
EndStep::EndStep(QWidget* parent, const Customer& customer, SaleDraft& draft)
    : SaleStep(parent), order_fields_(draft) {
    auto* details = section(this, "End of transaction");
    auto* form = new QFormLayout(details);
    form->setVerticalSpacing(10);

    const auto customer_name = to_qstring(customer.code + " - " + customer.name);
    form_row(form, "Customer", label(details, customer_name, "field-label"));
    order_fields_.add_order_and_delivery(form);
    form_row(form, "Invoice comments", order_fields_.add_comments(details));

    const auto totals = total_lines(draft.lines);
    form_row(form, "Lines", label(details, QString::number(draft.lines.size())));
    form_row(form, "Goods (USD)", label(details, to_qstring(money(totals.goods))));
    form_row(form, "Tax (USD)", label(details, to_qstring(money(totals.tax))));

    auto* total = label(details, to_qstring(money(totals.total)), "total");
    total->setObjectName("saleTotal");
    form_row(form, "Total (USD)", total);

    content()->addWidget(details);
    content()->addWidget(label(this, "Sell (F2) opens Method of Payment and completes the sale.", "hint"));
    content()->addStretch();
}
}
