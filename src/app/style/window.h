#pragma once

#include <QDialog>

#include <string>

class QScrollArea;

namespace autopart::app {
class TitleBar;

class Window : public QDialog {
public:
    Window(QWidget* owner, const QString& title, int width, int height);
    void open_window();

    static QWidget* home;
    static std::string operator_code;

protected:
    QWidget* body() const { return body_; }

    QWidget* reset_body();

    void show_body() { body_->show(); }

    bool nativeEvent(const QByteArray& type, void* message, qintptr* result) override;

private:
    TitleBar* title_bar_;
    QScrollArea* scroller_;
    QWidget* body_;

    void add_body();
};
}
