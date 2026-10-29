#pragma once

#include <QWidget>

#include <functional>

class QTabBar;

namespace autopart::app {
class StepHeader : public QWidget {
public:
    StepHeader(
        QWidget* parent, int step_index, const QString& sale_state, std::function<void(int)> choose_step
    );

private:
    int step_index_;
    std::function<void(int)> choose_step_;
    QTabBar* tabs_;

    void request_step();
};
}
