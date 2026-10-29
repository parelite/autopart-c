#include "style/key_bindings.h"
#include "style/guarded.h"
#include "style/message.h"

#include <QCoreApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QShortcut>

namespace autopart::app {
namespace {
class KeyFilter : public QObject {
public:
    KeyFilter(QWidget* control, std::function<bool(int)> handler)
        : QObject(control), control_(control), handler_(std::move(handler)) {}

protected:
    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() != QEvent::KeyPress) {
            return false;
        }

        const auto* press = static_cast<QKeyEvent*>(event);
        if (press->modifiers() & (Qt::ControlModifier | Qt::AltModifier)) {
            return false;
        }

        try {
            return handler_(press->key());
        } catch (const std::exception& error) {
            report_error(control_, error);
            return true;
        }
    }

private:
    QWidget* control_;
    std::function<bool(int)> handler_;
};
}

void on_key(QWidget* owner, int key, std::function<void()> action) {
    auto* shortcut = new QShortcut(QKeySequence(key), owner);
    QObject::connect(shortcut, &QShortcut::activated, owner, guarded(owner, std::move(action)));
}

void on_enter(QLineEdit* field, std::function<void()> action) {
    QObject::connect(field, &QLineEdit::returnPressed, field, guarded(field->window(), std::move(action)));
}

void on_key_press(QWidget* control, std::function<bool(int key)> handler) {
    control->installEventFilter(new KeyFilter(control, std::move(handler)));
}

void enter_moves_on(QLineEdit* field) {
    QObject::connect(field, &QLineEdit::returnPressed, field, [field] {
        QCoreApplication::postEvent(field, new QKeyEvent(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier));
    });
}
}
