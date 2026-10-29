#pragma once

#include <QWidget>

class QVBoxLayout;

namespace autopart::app {
class SaleStep : public QWidget {
public:
    explicit SaleStep(QWidget* parent);

    virtual void capture() {}

    virtual void focus_entry() {}

    virtual void search() {}

    virtual void show_operator() {}

protected:
    QVBoxLayout* content() const { return content_; }

private:
    QVBoxLayout* content_;
};
}
