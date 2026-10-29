#pragma once

#include "point_of_sale/order_fields.h"
#include "point_of_sale/sale_step.h"

namespace autopart::app {
class EndStep : public SaleStep {
public:
    EndStep(QWidget* parent, const Customer& customer, SaleDraft& draft);

    void capture() override { order_fields_.capture(); }

private:
    OrderFields order_fields_;
};
}
