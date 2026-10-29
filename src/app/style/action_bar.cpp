#include "style/action_bar.h"
#include "style/button.h"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>

namespace autopart::app {
QHBoxLayout* action_bar(QVBoxLayout* layout) {
    auto* bar = new QFrame(layout->parentWidget());
    bar->setProperty("role", "actions");

    auto* actions = new QHBoxLayout(bar);
    actions->setContentsMargins(0, 4, 0, 0);
    actions->setSpacing(2);
    layout->addWidget(bar);
    return actions;
}

void confirm_actions(
    QVBoxLayout* layout, QDialog* dialog, const QString& caption, std::function<void()> action
) {
    auto* page = layout->parentWidget();
    auto* actions = action_bar(layout);

    actions->addStretch();
    actions->addWidget(button(page, "Cancel", [dialog] { dialog->reject(); }));
    actions->addWidget(shortcut_button(page, caption, std::move(action), "primary"));
}
}
