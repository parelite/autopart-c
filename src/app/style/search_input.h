#pragma once

#include <QLineEdit>

#include <functional>

class QTimer;

namespace autopart::app {
class SearchInput : public QLineEdit {
public:
    SearchInput(QWidget* parent, const QString& placeholder, std::function<void()> search);
    void replace_text(const QString& text);
    void run_pending_search();

private:
    std::function<void()> search_;
    QTimer* pause_;
};
}
