#include "style/title_bar.h"
#include "style/caption_button.h"
#include "style/theme.h"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QStyle>
#include <QWindow>

#include <dwmapi.h>
#include <windows.h>
#include <windowsx.h>

namespace autopart::app {
namespace {
bool is_native_windows() {
    return QApplication::platformName() == "windows";
}

int frame_thickness(HWND window) {
    const UINT dpi = GetDpiForWindow(window);
    return GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
}

bool drags_window(const QWidget* widget) {
    return !widget || qobject_cast<const QLabel*>(widget) ||
           widget->metaObject() == &QWidget::staticMetaObject;
}

int edge_hit(const POINT& point, const RECT& client, int edge) {
    const bool is_left = point.x < edge;
    const bool is_right = point.x >= client.right - edge;

    if (point.y >= client.bottom - edge) {
        return is_left ? HTBOTTOMLEFT : is_right ? HTBOTTOMRIGHT : HTBOTTOM;
    }
    if (point.y < edge && (is_left || is_right)) {
        return is_left ? HTTOPLEFT : HTTOPRIGHT;
    }
    if (is_left || is_right) {
        return is_left ? HTLEFT : HTRIGHT;
    }
    return point.y < edge / 2 ? HTTOP : HTNOWHERE;
}

void keep_on_monitor(const MSG& message) {
    if (!IsZoomed(message.hwnd)) {
        return;
    }
    const int edge = frame_thickness(message.hwnd);
    InflateRect(&reinterpret_cast<NCCALCSIZE_PARAMS*>(message.lParam)->rgrc[0], -edge, -edge);
}
}

TitleBar::TitleBar(QWidget* window, const QString& title, Style style)
    : QWidget(window),
      window_(window),
      style_(style),
      title_(new QLabel(title, this)),
      content_(new QHBoxLayout),
      minimize_(new CaptionButton(this, CaptionButton::Kind::minimize)),
      maximize_(new CaptionButton(this, CaptionButton::Kind::maximize)),
      close_(new CaptionButton(this, CaptionButton::Kind::close)) {
    setObjectName("titleBar");
    setProperty("tone", style == Style::branded ? "dark" : "light");
    setFixedHeight(style == Style::branded ? 36 : 28);
    title_->setObjectName("windowTitle");
    build_layout();

    connect(minimize_, &QAbstractButton::clicked, window, &QWidget::showMinimized);
    connect(maximize_, &QAbstractButton::clicked, this, &TitleBar::toggle_maximized);
    connect(close_, &QAbstractButton::clicked, window, &QWidget::close);
    window->setWindowFlag(Qt::FramelessWindowHint);
    window->installEventFilter(this);
}

void TitleBar::build_layout() {
    content_->setContentsMargins(12, 0, 12, 0);
    content_->setSpacing(4);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(style_ == Style::branded ? 14 : 10, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(title_);
    layout->addLayout(content_, 1);
    layout->addWidget(minimize_);
    layout->addWidget(maximize_);
    layout->addWidget(close_);
}

void TitleBar::toggle_maximized() {
    window_->isMaximized() ? window_->showNormal() : window_->showMaximized();
}

bool TitleBar::is_resizable() const {
    return window_->minimumSize() != window_->maximumSize();
}

void TitleBar::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), theme::chrome);

    if (style_ == Style::compact) {
        painter.fillRect(QRect(0, height() - 1, width(), 1), QColor(34, 33, 43));
    } else if (window_->isActiveWindow()) {
        painter.fillRect(QRect(0, 0, width(), 2), theme::accent);
    }
}

bool TitleBar::eventFilter(QObject* watched, QEvent* event) {
    switch (event->type()) {
    case QEvent::WinIdChange:
    case QEvent::Show:
        apply_frame();
        break;
    case QEvent::WindowStateChange:
    case QEvent::ActivationChange:
        sync_state();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void TitleBar::sync_state() {
    maximize_->setVisible(is_resizable());
    title_->setProperty("inactive", !window_->isActiveWindow());
    title_->style()->unpolish(title_);
    title_->style()->polish(title_);

    update();
    minimize_->update();
    maximize_->update();
    close_->update();
}

void TitleBar::apply_frame() {
    sync_state();
    if (!is_native_windows() || !window_->windowHandle()) {
        return;
    }

    // Qt strips these from a frameless window; without them Windows will not snap, resize or animate it.
    const auto handle = reinterpret_cast<HWND>(window_->winId());
    const auto style = GetWindowLongPtrW(handle, GWL_STYLE);
    const LONG_PTR framed_style =
        (style & ~WS_POPUP) | WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    if (framed_style != style) {
        SetWindowLongPtrW(handle, GWL_STYLE, framed_style);
    }

    const MARGINS margins{0, 0, 1, 0};
    DwmExtendFrameIntoClientArea(handle, &margins);
    const DWM_WINDOW_CORNER_PREFERENCE corners = DWMWCP_ROUND;
    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof corners);

    if (framed_style != style) {
        const UINT frame_only =
            SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER;
        SetWindowPos(handle, nullptr, 0, 0, 0, 0, frame_only);
    }
}

qintptr TitleBar::hit_test(void* native_window, int x, int y) const {
    const auto handle = static_cast<HWND>(native_window);
    POINT point{x, y};
    ScreenToClient(handle, &point);

    if (!IsZoomed(handle) && is_resizable()) {
        RECT client;
        GetClientRect(handle, &client);
        const int hit = edge_hit(point, client, frame_thickness(handle));
        if (hit != HTNOWHERE) {
            return hit;
        }
    }

    const qreal ratio = window_->devicePixelRatioF();
    const QPoint local = mapFrom(window_, QPointF(point.x / ratio, point.y / ratio).toPoint());
    if (!rect().contains(local)) {
        return HTCLIENT;
    }
    // Answering HTMAXBUTTON is what makes Windows offer its snap layouts over the button.
    if (maximize_->isVisible() && maximize_->geometry().contains(local)) {
        return HTMAXBUTTON;
    }
    return drags_window(childAt(local)) ? HTCAPTION : HTCLIENT;
}

void TitleBar::press_maximize_button(bool is_release) {
    maximize_->set_pressed(!is_release);
    if (is_release) {
        maximize_->click();
    }
}

bool TitleBar::native_event(void* native_message, qintptr* result) {
    if (!is_native_windows()) {
        return false;
    }

    const MSG& message = *static_cast<MSG*>(native_message);
    switch (message.message) {
    case WM_NCCALCSIZE:
        if (!message.wParam) {
            return false;
        }
        // Returning 0 claims the whole window as client area, which removes the system's own frame.
        keep_on_monitor(message);
        *result = 0;
        return true;
    case WM_NCHITTEST:
        *result = hit_test(message.hwnd, GET_X_LPARAM(message.lParam), GET_Y_LPARAM(message.lParam));
        return true;
    case WM_NCMOUSEMOVE: {
        maximize_->set_hot(message.wParam == HTMAXBUTTON);
        TRACKMOUSEEVENT tracking{sizeof tracking, TME_LEAVE | TME_NONCLIENT, message.hwnd, 0};
        TrackMouseEvent(&tracking);
        return false;
    }
    case WM_NCMOUSELEAVE:
        maximize_->set_hot(false);
        maximize_->set_pressed(false);
        return false;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCLBUTTONUP:
        if (message.wParam != HTMAXBUTTON) {
            return false;
        }
        press_maximize_button(message.message == WM_NCLBUTTONUP);
        *result = 0;
        return true;
    default:
        return false;
    }
}
}
