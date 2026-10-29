#include "style/csv_export.h"

#include <QFileDialog>

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace autopart::app {
std::string csv_text(const std::string& value) {
    const bool looks_like_formula =
        !value.empty() && std::string("=+-@").find(value.front()) != std::string::npos;
    std::string quoted = looks_like_formula ? "\"'" : "\"";

    for (const char character : value) {
        quoted += character;
        if (character == '"') {
            quoted += '"';
        }
    }
    return quoted + '"';
}

bool export_csv(QWidget* owner, const CsvExport& request) {
    const auto path =
        QFileDialog::getSaveFileName(owner, request.title, request.file_name, "CSV files (*.csv)");
    if (path.isEmpty()) {
        return false;
    }

    std::ofstream file{std::filesystem::path(path.toStdWString())};
    if (!file) {
        throw std::runtime_error("Cannot write the selected export file.");
    }

    file << request.contents;
    file.close();
    if (!file) {
        throw std::runtime_error("The " + request.subject + " export could not be completed.");
    }
    return true;
}
}
