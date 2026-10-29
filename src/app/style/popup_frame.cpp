#include "style/popup_frame.h"
#include "style/theme.h"

#include <QApplication>
#include <QEvent>
#include <QWidget>

#include <dwmapi.h>
#include <windows.h>

namespace autopart::app {
namespace {
void drop_legacy_shadow(QWidget* popup) {
    // Windows picks the shadow when the native window is created, so afterwards is too late.
    if (popup->testAttribute(Qt::WA_WState_Created) ||
        popup->windowFlags().testFlag(Qt::NoDropShadowWindowHint)) {
        return;
    }
    popup->setWindowFlag(Qt::NoDropShadowWindowHint);
}

void round_frame(QWidget* popup) {
    const auto handle = reinterpret_cast<HWND>(popup->winId());
    const DWM_WINDOW_CORNER_PREFERENCE corners = DWMWCP_ROUND;
    const BOOL is_dark = TRUE;
    const COLORREF edge =
        RGB(theme::border_strong.red(), theme::border_strong.green(), theme::border_strong.blue());

    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof corners);
    DwmSetWindowAttribute(handle, DWMWA_USE_IMMERSIVE_DARK_MODE, &is_dark, sizeof is_dark);
    DwmSetWindowAttribute(handle, DWMWA_BORDER_COLOR, &edge, sizeof edge);
}

class PopupFrameFilter : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (!watched->isWidgetType()) {
            return false;
        }

        auto* popup = static_cast<QWidget*>(watched);
        if (popup->windowType() != Qt::Popup) {
            return false;
        }

        if (event->type() == QEvent::Polish) {
            drop_legacy_shadow(popup);
        } else if (event->type() == QEvent::Show) {
            round_frame(popup);
        }
        return false;
    }
};
}

void install_popup_frames(QApplication& application) {
    application.installEventFilter(new PopupFrameFilter(&application));
}
}
