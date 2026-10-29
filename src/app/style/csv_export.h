#pragma once

#include <QString>

#include <string>

class QWidget;

namespace autopart::app {
std::string csv_text(const std::string& value);

struct CsvExport {
    QString title;
    QString file_name;
    std::string subject;
    std::string contents;
};

bool export_csv(QWidget* owner, const CsvExport& request);
}
