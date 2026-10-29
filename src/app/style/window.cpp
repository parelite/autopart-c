#include "style/window.h"
#include "style/title_bar.h"

#include <QApplication>
#include <QScreen>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>

#include <windows.h>

namespace autopart::app {
QWidget* Window::home = nullptr;
std::string Window::operator_code;

Window::Window(QWidget* owner, const QString& title, int width, int height)
    : QDialog(owner, Qt::Window | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint),
      title_bar_(new TitleBar(this, title, TitleBar::Style::compact)),
      scroller_(new QScrollArea(this)) {
    setWindowTitle(title + " | AutoPart");
    setMinimumSize(std::min(width, 760), std::min(height, 480));
    resize(QSize(width, height).boundedTo(screen()->availableGeometry().size() - QSize(48, 72)));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(title_bar_);
    layout->addWidget(scroller_);

    scroller_->setWidgetResizable(true);
    add_body();
}

void Window::add_body() {
    body_ = new QWidget;
    body_->setProperty("role", "page");
    scroller_->setWidget(body_);
}

QWidget* Window::reset_body() {
    auto* old_body = scroller_->takeWidget();
    old_body->hide();
    old_body->deleteLater();

    add_body();
    return body_;
}

void Window::open_window() {
    connect(this, &QDialog::finished, this, &QObject::deleteLater);

    if (QApplication::platformName() == "windows") {
        // Windows gives an owned window no taskbar button unless it asks for one.
        const auto handle = reinterpret_cast<HWND>(winId());
        SetWindowLongPtrW(handle, GWL_EXSTYLE, GetWindowLongPtrW(handle, GWL_EXSTYLE) | WS_EX_APPWINDOW);
    }

    show();
    raise();
    activateWindow();
}

bool Window::nativeEvent(const QByteArray& type, void* message, qintptr* result) {
    return title_bar_->native_event(message, result) || QDialog::nativeEvent(type, message, result);
}
}
