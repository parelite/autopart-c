#pragma once

#include <QAbstractButton>

namespace autopart::app {
class CaptionButton : public QAbstractButton {
public:
    enum class Kind { minimize, maximize, close };

    CaptionButton(QWidget* parent, Kind kind);
    void set_hot(bool is_hot);
    void set_pressed(bool is_pressed);

protected:
    void paintEvent(QPaintEvent*) override;
    void enterEvent(QEnterEvent*) override;
    void leaveEvent(QEvent*) override;

private:
    Kind kind_;
    bool is_hot_ = false;
    bool is_pressed_ = false;

    QChar glyph() const;
};
}
