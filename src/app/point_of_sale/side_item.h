#pragma once

#include <QAbstractButton>
#include <QString>

#include <functional>

namespace autopart::app {
struct SideEntry {
    QString caption;
    std::function<void()> action;
};

class SideItem : public QAbstractButton {
public:
    SideItem(QWidget* parent, const SideEntry& entry, int shortcut_digit = 0);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    int shortcut_digit_;

    void paint_background(QPainter& painter, const QRect& area) const;
    void paint_shortcut(QPainter& painter, const QRect& area) const;
    void paint_caption(QPainter& painter, const QRect& area) const;
};
}
