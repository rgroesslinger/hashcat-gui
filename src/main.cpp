/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "appearance.h"
#include "mainwindow.h"
#include "settingsmanager.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QMessageBox>
#include <QStringList>
#include <QTranslator>
#include <array>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // The organization name is deliberately left unset: QSettings passes the
    // application name as its organization, and setting QCoreApplication's
    // organization in addition would change QStandardPaths::AppDataLocation
    // (and with it the location of the session file)
    QApplication::setApplicationName(QStringLiteral("hashcat-gui"));
    QApplication::setApplicationVersion(QStringLiteral(HASHCAT_GUI_VERSION));

    // Standard --help / --version handling. parser.process() exits the
    // process on either option, so the main window is never created and no
    // dialog opens - handy for smoke-testing the binary.
    QCommandLineParser parser;
    parser.setApplicationDescription(QApplication::applicationName());
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(a);

    // Let the desktop match the window to the XDG desktop entry
    // to resolve the installed hicolor icon by name
    QApplication::setDesktopFileName(QStringLiteral("hashcat-gui"));

    // The color scheme the user chose. An empty scheme leaves the decision
    // to the desktop, so the application keeps out of it.
    Appearance::applyColorScheme(SettingsManager::instance().getKey<QString>(
        AppConstants::SettingsKeys::ColorScheme,
        AppConstants::SettingsKeys::defaultOf<QString>(AppConstants::SettingsKeys::ColorScheme)));

    // Window and taskbar icon. Windows gets the full-bleed .ico; elsewhere the
    // icon theme is preferred. QIcon::fromTheme() cannot tell when the themed
    // SVG is unrenderable (no qsvg plugin): it looks valid but yields no
    // pixmap, so the result is probed and the embedded PNGs are used when it
    // comes up empty.
#ifdef Q_OS_WIN
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/hashcat-gui.ico")));
#else
    QIcon windowIcon = QIcon::fromTheme(QStringLiteral("hashcat-gui"));
    if (windowIcon.pixmap(32, 32).isNull()) {
        static constexpr auto iconSizes = std::to_array<int>({16, 22, 24, 32, 48, 64, 128, 256});
        for (int size : iconSizes) {
            windowIcon.addFile(
                QStringLiteral(":/icons/hicolor/%1x%1/apps/hashcat-gui.png").arg(size));
        }
    }
    QApplication::setWindowIcon(windowIcon);
#endif

    // Load the translation before the first widget exists. qt_add_translations()
    // embeds the catalogs under :/i18n; a build without LinguistTools has
    // nothing there and stays on the source strings. The locale's UI languages
    // are tried from most to least specific, so hashcat-gui_de.qm answers for
    // de, de_DE and de_AT alike.
    const QString language = SettingsManager::instance().getKey<QString>(
        AppConstants::SettingsKeys::Language,
        AppConstants::SettingsKeys::defaultOf<QString>(AppConstants::SettingsKeys::Language));

    const QLocale uiLocale = language.isEmpty() ? QLocale() : QLocale(language);

    // Qt's own texts: windeployqt writes a combined qt_<locale>.qm next to the
    // executable, while a Qt install has qtbase_<locale>.qm in its translations
    // path. Try both names in both places.
    const QStringList qtTranslationDirs{
        QDir(QCoreApplication::applicationDirPath())
            .filePath(QString(AppConstants::Files::QtTranslationsDirectory)),
        QLibraryInfo::path(QLibraryInfo::TranslationsPath)};
    QTranslator qtTranslator;
    for (const QString &dir : qtTranslationDirs) {
        if (qtTranslator.load(uiLocale, QStringLiteral("qtbase"), QStringLiteral("_"), dir,
                              QStringLiteral(".qm"))
            || qtTranslator.load(uiLocale, QStringLiteral("qt"), QStringLiteral("_"), dir,
                                 QStringLiteral(".qm"))) {
            QApplication::installTranslator(&qtTranslator);
            break;
        }
    }

    QTranslator translator;
    if (translator.load(uiLocale, QStringLiteral("hashcat-gui"), QStringLiteral("_"),
                        QStringLiteral(":/i18n"), QStringLiteral(".qm"))) {
        QApplication::installTranslator(&translator);
    }

    // Report a settings file the reader could not parse before the window
    // opens; the settings dialog offers to move it aside when saving.
    const SettingsManager &settings = SettingsManager::instance();
    const QSettings::Status settingsStatus = settings.status();
    if (settingsStatus != QSettings::NoError) {
        QMessageBox box(QMessageBox::Warning, QApplication::applicationName(),
                        SettingsManager::errorText(settingsStatus, settings.fileName()),
                        QMessageBox::Ok);
        box.setTextFormat(Qt::PlainText);
        box.exec();
    }

    MainWindow w;
    // Between construction and show: the window must not paint the default
    // state first, and the first fit to the content measures the restored one.
    w.restoreSession();
    w.show();

    return QApplication::exec();
}
