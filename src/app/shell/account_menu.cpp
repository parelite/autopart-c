#include "shell/account_menu.h"
#include "style/guarded.h"
#include "style/label.h"
#include "style/text_conversion.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QWidgetAction>

namespace autopart::app {
AccountMenu::AccountMenu(QWidget* parent, const Operator& person, const Branch& branch) : QMenu(parent) {
    setObjectName("accountMenu");

    auto* card = new QWidget(this);
    card->setObjectName("accountHeader");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(2);
    layout->addWidget(label(card, to_qstring(person.name), "field-label"));

    const QString workplace =
        QString::fromUtf8("Operator %1  ·  %2 %3")
            .arg(to_qstring(person.code), to_qstring(branch.code), to_qstring(branch.name));
    layout->addWidget(label(card, workplace, "hint"));

    auto* header = new QWidgetAction(this);
    header->setDefaultWidget(card);
    addAction(header);
    addSeparator();
}

void AccountMenu::add_command(const QString& caption, std::function<void()> action) {
    connect(addAction(caption), &QAction::triggered, this, guarded(parentWidget(), std::move(action)));
}

void AccountMenu::open_below(const QWidget* control) {
    ensurePolished();
    const QPoint corner = control->mapToGlobal(QPoint(control->width(), control->height() + 6));
    exec(corner - QPoint(sizeHint().width(), 0));
}
}
