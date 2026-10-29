#pragma once

#include "shell/module.h"

#include <QWidget>

namespace autopart::app {
class KeyTile;

class KeyGrid : public QWidget {
public:
    using AssignKey = std::function<void(int key, const QString& module)>;

    KeyGrid(QWidget* parent, const std::vector<Module>& modules, AssignKey assign);

    void refresh();
    void focus_first_key();

private:
    const std::vector<Module>& modules_;
    AssignKey assign_;
    std::vector<KeyTile*> tiles_;

    KeyTile* build_tile(int key);
    void choose_module(const KeyTile* tile);
};
}
