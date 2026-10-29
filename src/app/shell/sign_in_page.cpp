#include "shell/sign_in_page.h"
#include "shell/account.h"
#include "storage/trading_store.h"
#include "style/button.h"
#include "style/form_field.h"
#include "style/input.h"
#include "style/key_bindings.h"
#include "style/label.h"
#include "style/text_conversion.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

namespace autopart::app {
SignInPage::SignInPage(QWidget* parent, TradingStore& store, std::function<void(const Operator&)> signed_in)
    : QWidget(parent), store_(store), signed_in_(std::move(signed_in)) {
    setObjectName("signIn");
    setProperty("role", "page");
    setAttribute(Qt::WA_StyledBackground);

    auto* row = new QHBoxLayout;
    row->addStretch();
    row->addWidget(build_card());
    row->addStretch();

    auto* layout = new QVBoxLayout(this);
    layout->addStretch(2);
    layout->addLayout(row);
    layout->addStretch(3);

    connect_fields();
}

QWidget* SignInPage::build_card() {
    auto* card = new QFrame(this);
    card->setProperty("role", "summary");
    card->setFixedWidth(400);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(10);
    build_heading(layout);
    build_fields(layout);
    build_messages(layout);

    auto* sign_in = button(card, "Sign in", [this] { submit(); }, "primary");
    sign_in->setMinimumHeight(28);
    layout->addWidget(sign_in);

    const QString hint = store_.is_demo() ? "Demo data: try operator SD7847 with PIN 1234."
                                          : "A new database starts with operator ADM.";
    layout->addWidget(label(card, hint, "hint"));
    return card;
}

void SignInPage::build_heading(QVBoxLayout* layout) {
    auto* card = layout->parentWidget();
    branch_ = label(card, "Parts counter", "subtitle");

    auto* heading = new QVBoxLayout;
    heading->setSpacing(2);
    heading->addWidget(label(card, "Sign in", "title"));
    heading->addWidget(branch_);
    layout->addLayout(heading);
}

void SignInPage::build_fields(QVBoxLayout* layout) {
    auto* card = layout->parentWidget();
    code_ = input(card);
    code_->setObjectName("operatorSignIn");
    code_->setMaxLength(12);
    uppercase(code_);
    pin_ = pin_input(card);
    confirmation_ = pin_input(card);
    confirmation_->setObjectName("confirmPin");

    layout->addWidget(form_field(card, "Operator code", code_));
    layout->addWidget(form_field(card, "PIN", pin_));
    confirmation_field_ = form_field(card, "Confirm new PIN", confirmation_);
    confirmation_field_->hide();
    layout->addWidget(confirmation_field_);
}

void SignInPage::build_messages(QVBoxLayout* layout) {
    auto* card = layout->parentWidget();
    notice_ = label(card, {}, "notice");
    error_ = label(card, {}, "part-note");
    error_->setObjectName("signInError");

    for (auto* message : {notice_, error_}) {
        message->setWordWrap(true);
        message->hide();
        layout->addWidget(message);
    }
}

void SignInPage::connect_fields() {
    connect(code_, &QLineEdit::textEdited, this, &SignInPage::leave_first_sign_in);
    on_enter(code_, [this] { focus_field(pin_); });
    on_enter(pin_, [this] { submit_pin(); });
    on_enter(confirmation_, [this] { submit(); });
}

void SignInPage::show_branch(const QString& caption) {
    branch_->setText(caption);
}

void SignInPage::reset() {
    const QString last_code = QSettings().value("account/last").toString();
    code_->setText(last_code);
    pin_->clear();
    confirmation_->clear();
    leave_first_sign_in();
    focus_field(last_code.isEmpty() ? code_ : pin_);
}

void SignInPage::submit_pin() {
    if (confirmation_field_->isVisible()) {
        focus_field(confirmation_);
        return;
    }
    submit();
}

void SignInPage::submit() {
    const auto code = trimmed_string(code_->text());
    if (code.empty()) {
        show_error("Enter your operator code.", code_);
        return;
    }

    Operator person;
    try {
        person = store_.find_operator(code);
    } catch (const std::exception&) {
        show_error(to_qstring("No operator has the code " + code + ". Check the code and try again."), code_);
        return;
    }

    if (person.pin_hash.empty()) {
        if (!choose_first_pin(person)) {
            return;
        }
    } else if (pin_hash(person.code, pin_->text()) != person.pin_hash) {
        show_error(to_qstring("That PIN is not right for " + person.code + ". Try again."), pin_);
        return;
    }

    pin_->clear();
    confirmation_->clear();
    QSettings().setValue("account/last", to_qstring(person.code));
    signed_in_(person);
}

bool SignInPage::choose_first_pin(Operator& person) {
    if (!confirmation_field_->isVisible()) {
        ask_for_first_pin(person);
        return false;
    }

    try {
        require_valid_pin(pin_->text(), confirmation_->text());
    } catch (const std::exception& error) {
        confirmation_->clear();
        show_error(error.what(), pin_);
        return false;
    }

    person.pin_hash = pin_hash(person.code, pin_->text());
    store_.set_operator_pin(person.code, person.pin_hash);
    return true;
}

void SignInPage::ask_for_first_pin(const Operator& person) {
    error_->hide();
    notice_->setText(
        to_qstring("First sign-in for " + person.name + ". Choose a PIN of 4 to 8 digits and enter it twice.")
    );
    notice_->show();
    confirmation_field_->show();
    focus_field(pin_);
}

void SignInPage::leave_first_sign_in() {
    confirmation_field_->hide();
    notice_->hide();
    error_->hide();
}

void SignInPage::show_error(const QString& text, QLineEdit* field) {
    notice_->hide();
    error_->setText(text);
    error_->show();
    focus_field(field);
}
}
