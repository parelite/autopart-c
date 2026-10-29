#pragma once

#include "point_of_sale/sale_step.h"
#include "point_of_sale/side_item.h"

#include <vector>

namespace autopart::app {
class InquiryStep : public SaleStep {
public:
    InquiryStep(QWidget* parent, const std::vector<SideEntry>& inquiries);
};
}
