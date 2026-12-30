/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MAINWINDOWTESTACCESS_H
#define MAINWINDOWTESTACCESS_H

#include "commandcontroller.h"
#include "hashcatoptions.h"
#include "hashtypecontroller.h"
#include "hashtypeloader.h"
#include "mainwindow.h"
#include "maskcontroller.h"
#include "masklibrarydialog.h"
#include "pathlistactions.h"
#include "sessioncontroller.h"
#include "statefile.h"

#include <QJsonObject>
#include <QSize>
#include <QStringList>

#include <memory>
#include <utility>

namespace Ui
{
class MainWindow;
}

// The one test seam into MainWindow's private surface: the friend declaration
// in mainwindow.h names this struct, and every entry here is deleted in the
// commit that turns it into a public unit API. No production API exists only
// for a test.
struct MainWindowTestAccess {
    static Ui::MainWindow *ui(MainWindow &window)
    {
        return window.ui;
    }

    static HashcatOptions collectHashcatOptions(MainWindow &window)
    {
        return window.m_commandController->collectOptions();
    }

    static const StateWidgetLists &stateWidgets(MainWindow &window)
    {
        return window.m_stateWidgets;
    }

    static QStringList generateArguments(MainWindow &window)
    {
        return window.m_commandController->arguments();
    }

    static void applyMaskLibrary(MainWindow &window, const MaskLibrary::Preset &applied)
    {
        window.m_maskController->applyPreset(applied);
    }

    static std::unique_ptr<MaskLibraryDialog> makeMaskLibraryDialog(MainWindow &window)
    {
        return window.m_maskController->makeDialog(&window);
    }

    static void updateMaskFeedback(MainWindow &window)
    {
        window.m_maskController->updateFeedback();
    }

    static void focusLaunchProblem(MainWindow &window,
                                   const LaunchValidator::LaunchProblem &problem)
    {
        window.focusProblemField(problem);
    }

    static void saveSession(MainWindow &window)
    {
        window.m_sessionController->save();
    }

    static void saveSessionAtShutdown(MainWindow &window)
    {
        window.m_sessionController->saveAtShutdown();
    }

    static QString sessionFile(MainWindow &window)
    {
        return window.m_sessionController->sessionFile();
    }

    static QStringList applySessionFile(MainWindow &window, const StateFile::Document &document)
    {
        return window.m_sessionController->applyDocument(document);
    }

    static void addPcfgRulesetNameClicked(MainWindow &window)
    {
        window.m_pcfgActions->addNameFromField();
    }

    static void reloadHashTypes(MainWindow &window)
    {
        window.m_hashTypeController->reload(window.fileMenuLabel(), window.settingsMenuLabel());
    }

    static bool applyIdentifiedHashType(MainWindow &window, int id,
                                        const std::optional<QString> &input)
    {
        return window.applyIdentifiedHashType(id, input);
    }

    static HashTypeLoader &hashTypeLoader(MainWindow &window)
    {
        return window.m_hashTypeController->m_loader;
    }

    static PotfileCheck &potfileCheck(MainWindow &window)
    {
        return *window.m_potfileCheck;
    }

    static void setPotfileCheck(MainWindow &window, std::unique_ptr<PotfileCheck> check)
    {
        window.m_potfileCheck = std::move(check);
    }

    static QString hashTypeBaseToolTip(MainWindow &window)
    {
        return window.m_hashTypeController->m_baseToolTip;
    }

    static void fitToContent(MainWindow &window)
    {
        window.fitToContent();
    }

    static QSize attackModeEnvelope(MainWindow &window, int wrapWidth)
    {
        return window.attackModeEnvelope(wrapWidth);
    }

    static int pendingHashTypeId(MainWindow &window)
    {
        return window.m_hashTypeController->pendingId();
    }

    static int previewRebuilds(MainWindow &window)
    {
        return window.m_commandController->rebuildCount();
    }

    static void flushCommandPreview(MainWindow &window)
    {
        window.m_commandController->rebuild();
    }

    static QJsonObject defaultSnapshot(MainWindow &window)
    {
        return window.m_sessionController->m_defaults.value_or(QJsonObject{});
    }
};

#endif // MAINWINDOWTESTACCESS_H
