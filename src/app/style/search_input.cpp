#include "style/search_input.h"
#include "style/guarded.h"

#include <QTimer>

namespace autopart::app {
SearchInput::SearchInput(QWidget* parent, const QString& placeholder, std::function<void()> search)
    : QLineEdit(parent), search_(guarded(parent->window(), std::move(search))), pause_(new QTimer(this)) {
    setPlaceholderText(placeholder);
    setClearButtonEnabled(true);
    setMaxLength(200);
    setMinimumWidth(70);

    pause_->setSingleShot(true);
    pause_->setInterval(150);
    connect(pause_, &QTimer::timeout, this, search_);
    connect(this, &QLineEdit::textChanged, pause_, qOverload<>(&QTimer::start));
}

void SearchInput::replace_text(const QString& text) {
    setText(text);
    pause_->stop();
}

void SearchInput::run_pending_search() {
    if (!pause_->isActive()) {
        return;
    }
    pause_->stop();
    search_();
}
}
