#include "point_of_sale/sale_step.h"

#include <QVBoxLayout>

namespace autopart::app {
SaleStep::SaleStep(QWidget* parent) : QWidget(parent), content_(new QVBoxLayout(this)) {
    content_->setContentsMargins(0, 0, 0, 0);
    content_->setSpacing(10);
}
}
