#pragma once

#include <QWidget>

class QHBoxLayout;
class QLabel;

namespace autopart::app {
class CaptionButton;

class TitleBar : public QWidget {
public:
    enum class Style { branded, compact };

    TitleBar(QWidget* window, const QString& title, Style style);

    QHBoxLayout* content() const { return content_; }

    bool native_event(void* native_message, qintptr* result);

protected:
    void paintEvent(QPaintEvent*) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QWidget* window_;
    Style style_;
    QLabel* title_;
    QHBoxLayout* content_;
    CaptionButton* minimize_;
    CaptionButton* maximize_;
    CaptionButton* close_;

    void build_layout();
    void apply_frame();
    void sync_state();
    void toggle_maximized();
    bool is_resizable() const;
    qintptr hit_test(void* native_window, int x, int y) const;
    void press_maximize_button(bool is_release);
};
}
