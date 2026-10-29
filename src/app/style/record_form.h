#pragma once

#include <QString>

#include <functional>
#include <string>
#include <utility>
#include <vector>

class QDialog;
class QGridLayout;
class QLineEdit;
class QVBoxLayout;

namespace autopart::app {
std::vector<QLineEdit*>
record_fields(QGridLayout* grid, const std::vector<std::pair<QString, std::string>>& captioned_values);

struct RecordActions {
    std::function<void()> find;
    std::function<void()> start_new;
    std::function<void()> save;
};

void record_actions(
    QVBoxLayout* layout, QDialog* dialog, const QString& record, const RecordActions& handlers
);
}
