/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "aboutdialog.h"
#include "appconstants.h"
#include "backendinfodialog.h"
#include "hashcatquerytesthelpers.h"
#include "identifydialog.h"
#include "mainwindow.h"
#include "mainwindowtestaccess.h"
#include "masklibrary.h"
#include "masklibrarydialog.h"
#include "potfile/potfileinspector.h"
#include "potfile/potfileresultsdialog.h"
#include "settingsdialog.h"
#include "testenvironment.h"
#include "ui_mainwindow.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QMenu>
#include <QSet>
#include <QStringList>
#include <QTabWidget>
#include <QTest>
#include <QTranslator>
#include <QtConcurrent/QtConcurrentRun>

#ifdef HASHCAT_GUI_QM_EMBEDDED
namespace
{
using TestEnvironment::mnemonicOf;

HashcatQuery quietQuery()
{
    return [](const QString &, const QStringList &, int, const HashcatRunner::CancelToken &) {
        return QtConcurrent::run([] { return normalResult(); });
    };
}

QStringList mnemonicProblems(const QList<QPair<QString, QString>> &items,
                             const QSet<QChar> &forbidden = {})
{
    QSet<QChar> seen;
    QStringList problems;
    for (const auto &[text, where] : items) {
        const QChar mnemonic = mnemonicOf(text);
        if (mnemonic.isNull()) {
            continue;
        }
        if (seen.contains(mnemonic)) {
            problems << QStringLiteral("duplicate mnemonic %1 (%2)").arg(mnemonic).arg(where);
        } else if (forbidden.contains(mnemonic)) {
            problems
                << QStringLiteral("mnemonic %1 (%2) shadows the menu bar").arg(mnemonic).arg(where);
        }
        seen.insert(mnemonic);
    }
    return problems;
}

QList<QPair<QString, QString>> actionTexts(const QMenu *menu)
{
    QList<QPair<QString, QString>> texts;
    const QList<QAction *> actions = menu->actions();
    for (const QAction *action : actions) {
        if (!action->isSeparator() && action->isEnabled()) {
            texts.append({action->text(), action->text()});
        }
    }
    return texts;
}

QList<QPair<QString, QString>> widgetTexts(const QWidget &widget)
{
    QList<QPair<QString, QString>> texts;
    const QList<QLabel *> labels = widget.findChildren<QLabel *>();
    for (const QLabel *label : labels) {
        texts.append({label->text(), label->objectName()});
    }
    const QList<QAbstractButton *> buttons = widget.findChildren<QAbstractButton *>();
    for (const QAbstractButton *button : buttons) {
        texts.append({button->text(), button->objectName()});
    }
    return texts;
}

QStringList mainWindowProblems(MainWindow &window)
{
    QStringList problems;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    for (const QMenu *menu : {ui->menuFile, ui->menuTools, ui->menuHelp}) {
        const QStringList menuProblems = mnemonicProblems(actionTexts(menu));
        for (const QString &problem : menuProblems) {
            problems << QStringLiteral("%1: %2").arg(menu->title(), problem);
        }
    }

    QSet<QChar> menuMnemonics;
    const QList<QAction *> barActions = ui->menuBar->actions();
    for (const QAction *action : barActions) {
        const QChar mnemonic = mnemonicOf(action->text());
        if (!mnemonic.isNull()) {
            menuMnemonics.insert(mnemonic);
        }
    }

    const QList<QLabel *> labels = window.findChildren<QLabel *>();
    const auto checkVisibleSet = [&](const QString &where) {
        QList<QPair<QString, QString>> texts;
        for (const QLabel *label : labels) {
            if (label->isVisibleTo(&window)) {
                texts.append({label->text(), label->objectName()});
            }
        }
        const QStringList visibleProblems = mnemonicProblems(texts, menuMnemonics);
        for (const QString &problem : visibleProblems) {
            problems << QStringLiteral("%1: %2").arg(where, problem);
        }
    };

    for (int tab = 0; tab < ui->tabWidget_main->count(); ++tab) {
        ui->tabWidget_main->setCurrentIndex(tab);
        if (ui->tabWidget_main->widget(tab) != ui->tab_attack) {
            checkVisibleSet(ui->tabWidget_main->tabText(tab));
            continue;
        }
        for (int mode = 0; mode < ui->comboBox_attack->count(); ++mode) {
            ui->comboBox_attack->setCurrentIndex(mode);
            checkVisibleSet(ui->comboBox_attack->itemText(mode));
        }
    }
    return problems;
}

QStringList dialogProblems(const QWidget &dialog, const QString &name)
{
    const QStringList problems = mnemonicProblems(widgetTexts(dialog));
    QStringList named;
    for (const QString &problem : problems) {
        named << QStringLiteral("%1: %2").arg(name, problem);
    }
    return named;
}
} // namespace
#endif

class TestTranslatedMnemonics : public QObject
{
    Q_OBJECT

private slots:
    void everySupportedLanguageHasUniqueMnemonics();
};

void TestTranslatedMnemonics::everySupportedLanguageHasUniqueMnemonics()
{
#ifndef HASHCAT_GUI_QM_EMBEDDED
    QSKIP("built without Qt6 LinguistTools - there are no catalogs to load");
#else
    TestEnvironment::useMissingHashcatPath();

    for (const auto &language : AppConstants::Languages::Available) {
        const QString code = QString::fromUtf8(language.code);
        QTranslator translator;
        if (code != QStringLiteral("en")) {
            QVERIFY2(translator.load(QStringLiteral(":/i18n/hashcat-gui_%1.qm").arg(code)),
                     qPrintable(code));
            QApplication::installTranslator(&translator);
        }

        QStringList problems;
        {
            MainWindow window;
            problems += mainWindowProblems(window);
        }
        {
            SettingsDialog dialog(nullptr, quietQuery());
            problems += dialogProblems(dialog, QStringLiteral("Settings"));
        }
        {
            IdentifyDialog dialog(nullptr, quietQuery());
            problems += dialogProblems(dialog, QStringLiteral("Identify"));
        }
        {
            PotfileInspectorDialog dialog;
            problems += dialogProblems(dialog, QStringLiteral("Potfile inspector"));
        }
        {
            PotfileResultsDialog dialog;
            problems += dialogProblems(dialog, QStringLiteral("Potfile results"));
        }
        {
            BackendInfoDialog dialog(nullptr, quietQuery());
            problems += dialogProblems(dialog, QStringLiteral("Backend information"));
        }
        {
            AboutDialog dialog;
            problems += dialogProblems(dialog, QStringLiteral("About"));
        }
        for (const AttackMode mode : {AttackMode::BruteForce, AttackMode::Hybrid}) {
            MaskLibraryDialog dialog(mode, false, MaskLibrary::Preset{});
            if (auto *tabs = dialog.findChild<QTabWidget *>()) {
                for (int tab = 0; tab < tabs->count(); ++tab) {
                    problems += dialogProblems(*tabs->widget(tab),
                                               QStringLiteral("Mask library/%1").arg(tab));
                }
            }
        }

        if (code != QStringLiteral("en")) {
            QApplication::removeTranslator(&translator);
        }

        QVERIFY2(problems.isEmpty(),
                 qPrintable(QStringLiteral("%1:\n%2").arg(code, problems.join(QLatin1Char('\n')))));
    }
#endif
}

int main(int argc, char *argv[])
{
    TestTranslatedMnemonics test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/true);
}

#include "tst_translatedmnemonics.moc"
