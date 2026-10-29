#include "shell/change_pin_window.h"
#include "shell/account.h"
#include "storage/trading_store.h"
#include "style/action_bar.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/page_layout.h"
#include "style/text_conversion.h"

#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include <stdexcept>

namespace autopart::app {
ChangePinWindow::ChangePinWindow(QWidget* owner, TradingStore& store, const Operator& person)
    : Window(owner, "Change PIN", 520, 500),
      store_(store),
      operator_code_(person.code),
      current_pin_(pin_input(body())),
      new_pin_(pin_input(body())),
      confirmation_(pin_input(body())) {
    setObjectName("changePin");

    auto* page = body();
    auto* layout = page_layout(page);
    page_description(layout, to_qstring(person.name + "  |  Operator " + person.code));
    layout->addWidget(form_field(page, "Current PIN", current_pin_));
    layout->addWidget(form_field(page, "New PIN", new_pin_));
    layout->addWidget(form_field(page, "Confirm new PIN", confirmation_));
    layout->addWidget(
        label(page, "Use 4 to 8 digits. You need the new PIN the next time you sign in.", "hint")
    );
    layout->addStretch();
    confirm_actions(layout, this, "Change PIN  F2", [this] { submit(); });

    enter_moves_on(current_pin_);
    enter_moves_on(new_pin_);
    on_enter(confirmation_, [this] { submit(); });
    focus_field(current_pin_);
}

void ChangePinWindow::submit() {
    const auto stored_hash = store_.find_operator(operator_code_).pin_hash;
    if (!stored_hash.empty() && pin_hash(operator_code_, current_pin_->text()) != stored_hash) {
        focus_field(current_pin_);
        throw std::runtime_error("The current PIN is not right.");
    }

    require_valid_pin(new_pin_->text(), confirmation_->text());
    store_.set_operator_pin(operator_code_, pin_hash(operator_code_, new_pin_->text()));
    accept();
}
}
