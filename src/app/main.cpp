#include "shell/main_window.h"
#include "storage/trading_store.h"
#include "style/theme.h"

#include <QApplication>

#include <filesystem>
#include <memory>
#include <string>

#include <windows.h>
#include <shellapi.h>

namespace {
struct Options {
    std::filesystem::path database;
    bool has_demo_data = true;
    QString scale;
    std::string branch;
};

QStringList command_line_arguments() {
    int count = 0;
    auto* arguments = CommandLineToArgvW(GetCommandLineW(), &count);

    QStringList result;
    for (int index = 1; index < count; ++index) {
        result << QString::fromWCharArray(arguments[index]);
    }
    LocalFree(arguments);
    return result;
}

Options read_options() {
    Options options;
    const std::filesystem::path local_data = qEnvironmentVariable("LOCALAPPDATA").toStdWString();
    options.database = local_data / "AutoPartCpp" / "autopart-demo.db";

    auto arguments = command_line_arguments();
    while (!arguments.isEmpty()) {
        const QString name = arguments.takeFirst();
        if (name == "--empty") {
            options.has_demo_data = false;
        } else if (arguments.isEmpty()) {
            break;
        } else if (name == "--db") {
            options.database = arguments.takeFirst().toStdWString();
        } else if (name == "--scale") {
            options.scale = arguments.takeFirst();
        } else if (name == "--branch") {
            options.branch = arguments.takeFirst().toUpper().toStdString();
        }
    }
    return options;
}

void configure_display(const QString& scale) {
    if (!scale.isEmpty()) {
        qputenv("QT_SCALE_FACTOR", scale.toUtf8());
    }
    // DirectWrite ignores QFont::NoSubpixelAntialias, so its ClearType fringes blur light text on dark.
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "windows:fontengine=freetype");
    }
    QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
}

void report_startup_error(const std::exception& error) {
    const auto message = QString(
                             "AutoPart could not start.\n\n%1\n\nCheck that the database folder is "
                             "writable, then reopen AutoPart."
    )
                             .arg(QString::fromUtf8(error.what()));
    MessageBoxW(
        nullptr, reinterpret_cast<LPCWSTR>(message.utf16()), L"AutoPart startup error", MB_OK | MB_ICONERROR
    );
}

std::unique_ptr<autopart::TradingStore> open_store(const Options& options) {
    try {
        if (options.database.has_parent_path()) {
            std::filesystem::create_directories(options.database.parent_path());
        }
        return std::make_unique<autopart::TradingStore>(options.database, options.has_demo_data);
    } catch (const std::exception& error) {
        report_startup_error(error);
        return nullptr;
    }
}
}

int main(int argc, char* argv[]) {
    const Options options = read_options();

    configure_display(options.scale);
    QApplication application(argc, argv);
    QApplication::setOrganizationName("AutoPart");
    QApplication::setApplicationName("AutoPart");
    autopart::app::theme::apply(application);

    const auto store = open_store(options);
    if (!store) {
        return 1;
    }

    autopart::app::MainWindow window(*store, options.branch);
    window.show();
    return application.exec();
}
