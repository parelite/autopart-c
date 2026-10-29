#include "point_of_sale/inquiry_step.h"
#include "style/section.h"

#include <QVBoxLayout>

namespace autopart::app {
InquiryStep::InquiryStep(QWidget* parent, const std::vector<SideEntry>& inquiries) : SaleStep(parent) {
    auto* group = section(this, "Inquiries");
    auto* group_layout = new QVBoxLayout(group);
    group_layout->setSpacing(2);

    for (const auto& inquiry : inquiries) {
        group_layout->addWidget(new SideItem(group, inquiry));
    }

    content()->addWidget(group);
    content()->addStretch();
}
}
