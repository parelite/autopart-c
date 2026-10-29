#include "style/guarded.h"
#include "style/message.h"

namespace autopart::app {
std::function<void()> guarded(QWidget* owner, std::function<void()> action) {
    return [owner, action = std::move(action)] {
        try {
            action();
        } catch (const std::exception& error) {
            report_error(owner, error);
        }
    };
}
}
