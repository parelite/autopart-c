#pragma once

#include <QAbstractButton>

namespace autopart::app {
struct Module;

class KeyTile : public QAbstractButton {
public:
    KeyTile(QWidget* parent, int key);

    int key() const { return key_; }

    const Module* module() const { return module_; }

    void show_module(const Module* module);

    QSize sizeHint() const override { return {180, 60}; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    int key_;
    const Module* module_ = nullptr;

    void paint_card(QPainter& painter) const;
    void paint_key(QPainter& painter) const;
    void paint_line(QPainter& painter, const QFont& font, const QString& line, const QRect& area) const;
};
}
