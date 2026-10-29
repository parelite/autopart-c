#pragma once

#include "sales/sale.h"
#include "style/window.h"

#include <string>

class QLabel;

namespace autopart::app {
class CardDialog : public Window {
public:
    CardDialog(QWidget* owner, Money amount);

    const std::string& method() const { return method_; }

private:
    std::string method_;
    QLabel* status_ = nullptr;

    void choose_method(int index);
    void decline();
};
}
