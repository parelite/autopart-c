#pragma once

#include <QIcon>

namespace autopart::app {
enum class Icon {
    quit,
    sell,
    remove,
    search,
    document,
    save,
    previous,
    next,
    card,
    cash,
    edit,
    stock,
    picture,
    catalogue,
    folder,
    refresh,
    account,
    back
};

QIcon icon(Icon type);
}
