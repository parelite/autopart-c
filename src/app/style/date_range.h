#pragma once

#include <QObject>

#include <functional>
#include <string>

class QLineEdit;
class QWidget;

namespace autopart::app {
class DateRange : public QObject {
public:
    DateRange(QWidget* parent, std::function<void()> entered);

    QLineEdit* from() const { return from_; }

    QLineEdit* to() const { return to_; }

    void clear();
    void set_enabled(bool enabled);
    void require_valid() const;
    bool includes(const std::string& date) const;

private:
    QLineEdit* from_;
    QLineEdit* to_;
};
}
