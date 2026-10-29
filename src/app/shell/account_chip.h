#pragma once

#include "sales/sale.h"

#include <QAbstractButton>

namespace autopart::app {
class AccountChip : public QAbstractButton {
public:
    explicit AccountChip(QWidget* parent);

    void show_operator(const Operator& person);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QString initials_;
    QString name_;
    QString code_;

    void paint_pill(QPainter& painter) const;
    void paint_avatar(QPainter& painter) const;
    int paint_text(QPainter& painter, const QFont& font, const QString& text, int left) const;
    void paint_chevron(QPainter& painter, int left) const;
};
}
