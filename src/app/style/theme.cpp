#include "style/theme.h"
#include "style/popup_frame.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QOperatingSystemVersion>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleHints>

#include <algorithm>

namespace autopart::app::theme {
namespace {
void apply_font(QApplication& application) {
    QFont font("Segoe UI");
    font.setPointSizeF(9);
    // With lighter hinting FreeType places glyphs between pixels, and the same letter is crisp in one place
    // and smeared in the next.
    font.setHintingPreference(QFont::PreferFullHinting);
    // ClearType leaves colour fringes on light text over a dark background.
    font.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
    application.setFont(font);

    for (const char* widget_class :
         {"QLineEdit",
          "QPlainTextEdit",
          "QComboBox",
          "QAbstractItemView",
          "QTableView",
          "QHeaderView",
          "QPushButton",
          "QCheckBox",
          "QLabel",
          "QMenu",
          "QMenuBar",
          "QToolTip"}) {
        application.setFont(font, widget_class);
    }
}

void apply_palette(QApplication& application) {
    QPalette palette;
    palette.setColor(QPalette::Window, desktop);
    palette.setColor(QPalette::Base, paper);
    palette.setColor(QPalette::AlternateBase, band);
    palette.setColor(QPalette::Button, raised);
    palette.setColor(QPalette::Light, hover);
    palette.setColor(QPalette::Midlight, raised);
    palette.setColor(QPalette::Mid, border);
    palette.setColor(QPalette::Dark, chrome);
    palette.setColor(QPalette::Shadow, Qt::black);
    palette.setColor(QPalette::Text, ink);
    palette.setColor(QPalette::WindowText, ink);
    palette.setColor(QPalette::ButtonText, ink);
    palette.setColor(QPalette::BrightText, on_accent);
    palette.setColor(QPalette::Highlight, selection);
    palette.setColor(QPalette::HighlightedText, ink);
    palette.setColor(QPalette::Link, accent_text);
    palette.setColor(QPalette::PlaceholderText, muted);
    palette.setColor(QPalette::ToolTipBase, raised);
    palette.setColor(QPalette::ToolTipText, ink);
    palette.setColor(QPalette::Accent, accent);

    for (const auto role :
         {QPalette::Text, QPalette::WindowText, QPalette::ButtonText, QPalette::PlaceholderText}) {
        palette.setColor(QPalette::Disabled, role, disabled_text);
    }
    application.setPalette(palette);
}

void apply_stylesheet(QApplication& application) {
    QFile sheet(":/style/autopart.qss");
    QString rules = sheet.open(QIODevice::ReadOnly) ? QString::fromUtf8(sheet.readAll()) : QString();

    const bool has_rounded_popups = QApplication::platformName() == "windows" &&
                                    QOperatingSystemVersion::current() >= QOperatingSystemVersion::Windows11;
    if (has_rounded_popups) {
        rules += "QMenu, QComboBox QAbstractItemView { border: none; }";
        install_popup_frames(application);
    }
    application.setStyleSheet(rules);
}
}

QFont bold(QFont font) {
    font.setWeight(QFont::DemiBold);
    return font;
}

QFont chip(QFont font) {
    font.setPointSizeF(std::max(8.0, font.pointSizeF() - 1.5));
    font.setWeight(QFont::DemiBold);
    return font;
}

void apply(QApplication& application) {
    application.setStyle(QStyleFactory::create("Fusion"));
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    apply_font(application);
    apply_palette(application);
    apply_stylesheet(application);
}
}
