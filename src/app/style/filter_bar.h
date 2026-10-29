#pragma once

#include <QString>

#include <functional>

class QGridLayout;
class QVBoxLayout;
class QWidget;

namespace autopart::app {
class FilterBar {
public:
    FilterBar(QVBoxLayout* layout, const QString& title);

    QWidget* section() const { return section_; }

    void add_field(const QString& caption, QWidget* control);
    void add(QWidget* control);
    void add_actions(std::function<void()> apply, std::function<void()> reset);

private:
    QWidget* section_;
    QGridLayout* filters_;
};
}
