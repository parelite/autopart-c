#include "style/record_form.h"
#include "style/action_bar.h"
#include "style/button.h"
#include "style/form_field.h"
#include "style/input.h"

#include <QDialog>
#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>

namespace autopart::app {
std::vector<QLineEdit*>
record_fields(QGridLayout* grid, const std::vector<std::pair<QString, std::string>>& captioned_values) {
    auto* parent = grid->parentWidget();
    std::vector<QLineEdit*> fields;

    for (const auto& [caption, value] : captioned_values) {
        const int field_index = static_cast<int>(fields.size());
        auto* field = input(parent, QString::fromStdString(value));

        grid->addWidget(form_field(parent, caption, field), field_index / 2, field_index % 2);
        fields.push_back(field);
    }

    uppercase(fields.front());
    return fields;
}

void record_actions(
    QVBoxLayout* layout, QDialog* dialog, const QString& record, const RecordActions& handlers
) {
    auto* page = layout->parentWidget();
    auto* actions = action_bar(layout);

    actions->addWidget(button(page, "Close", [dialog] { dialog->reject(); }));
    actions->addWidget(shortcut_button(page, "Find " + record + "  F5", handlers.find));
    actions->addWidget(shortcut_button(page, "New " + record + "  F6", handlers.start_new));
    actions->addStretch();
    actions->addWidget(shortcut_button(page, "Save " + record + "  F2", handlers.save, "primary"));
}
}
