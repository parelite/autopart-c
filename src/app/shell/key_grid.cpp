#include "shell/key_grid.h"
#include "shell/home_keys.h"
#include "shell/key_tile.h"
#include "style/guarded.h"
#include "style/key_bindings.h"

#include <QActionGroup>
#include <QGridLayout>
#include <QMenu>

namespace autopart::app {
KeyGrid::KeyGrid(QWidget* parent, const std::vector<Module>& modules, AssignKey assign)
    : QWidget(parent), modules_(modules), assign_(std::move(assign)) {
    auto* layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    for (int key = 1; key <= home_key_count; ++key) {
        auto* tile = build_tile(key);
        layout->addWidget(tile, (key - 1) / 5, (key - 1) % 5);
        tiles_.push_back(tile);
    }
}

KeyTile* KeyGrid::build_tile(int key) {
    auto* tile = new KeyTile(this, key);
    const auto open_module = [tile] {
        if (tile->module()) {
            tile->module()->open();
        }
    };

    connect(tile, &QAbstractButton::clicked, this, guarded(this, open_module));
    connect(tile, &QWidget::customContextMenuRequested, this, [this, tile] { choose_module(tile); });
    on_key(this, Qt::Key_F1 + key - 1, [tile] { tile->click(); });
    return tile;
}

void KeyGrid::choose_module(const KeyTile* tile) {
    const int key = tile->key();
    QMenu menu(this);
    menu.addSection(QString("F%1 opens").arg(key));

    const auto add_choice = [&](const QString& caption, const QString& module) {
        auto* action = menu.addAction(caption);
        connect(action, &QAction::triggered, this, [this, key, module] { assign_(key, module); });
        return action;
    };

    auto* choices = new QActionGroup(&menu);
    for (const auto& module : modules_) {
        auto* action = add_choice(module.caption, module.id);
        action->setCheckable(true);
        action->setChecked(tile->module() == &module);
        choices->addAction(action);
    }

    menu.addSeparator();
    add_choice("Clear this key", "");
    add_choice("Restore default", default_module(key));
    menu.exec(tile->mapToGlobal(QPoint(12, tile->height() - 6)));
}

void KeyGrid::refresh() {
    for (auto* tile : tiles_) {
        tile->show_module(find_module(modules_, assigned_module(tile->key())));
    }
}

void KeyGrid::focus_first_key() {
    tiles_.front()->setFocus();
}
}
