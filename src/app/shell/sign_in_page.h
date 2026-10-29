#pragma once

#include "sales/sale.h"

#include <QWidget>

#include <functional>

class QLabel;
class QLineEdit;
class QVBoxLayout;

namespace autopart {
class TradingStore;
}

namespace autopart::app {
class SignInPage : public QWidget {
public:
    SignInPage(QWidget* parent, TradingStore& store, std::function<void(const Operator&)> signed_in);

    void reset();
    void show_branch(const QString& caption);

private:
    TradingStore& store_;
    std::function<void(const Operator&)> signed_in_;
    QLabel* branch_ = nullptr;
    QLineEdit* code_ = nullptr;
    QLineEdit* pin_ = nullptr;
    QLineEdit* confirmation_ = nullptr;
    QWidget* confirmation_field_ = nullptr;
    QLabel* notice_ = nullptr;
    QLabel* error_ = nullptr;

    QWidget* build_card();
    void build_heading(QVBoxLayout* layout);
    void build_fields(QVBoxLayout* layout);
    void build_messages(QVBoxLayout* layout);
    void connect_fields();

    void submit();
    void submit_pin();
    bool choose_first_pin(Operator& person);
    void ask_for_first_pin(const Operator& person);
    void leave_first_sign_in();
    void show_error(const QString& text, QLineEdit* field);
};
}
