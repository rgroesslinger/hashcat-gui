/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef SESSIONCONTROLLER_H
#define SESSIONCONTROLLER_H

#include "statefile.h"
#include "statewidgets.h"

#include <QJsonObject>
#include <QObject>
#include <QStringList>

#include <optional>

namespace Ui
{
class MainWindow;
}

class CommandController;
class HashTypeController;
struct MainWindowTestAccess;

// The session between two runs and the explicit import/export: the stored
// values, the startup restore, and the one-shot reset to the constructor's
// defaults. Dialogs stay with the window.
class SessionController : public QObject
{
    Q_OBJECT

public:
    SessionController(Ui::MainWindow &ui, const StateWidgetLists &widgets,
                      CommandController &command, HashTypeController &hashTypes,
                      QObject *parent = nullptr);

    void captureDefaults();

    void restore();
    void save();
    void saveAtShutdown();
    [[nodiscard]] QStringList applyDocument(const StateFile::Document &document);
    [[nodiscard]] QJsonObject values();
    bool resetToDefaults();

    [[nodiscard]] QString sessionFile() const;

signals:
    void warningRequested(const QString &title, const QString &text);
    void recoveryRequested(const QString &file, const QString &message);
    // A run whose save was blocked by the stored session file; the window
    // offers to restore it.
    void recoveredSessionRequested(const QString &file);
    // True while a document or the defaults are written into the widgets. A
    // consumer that reacts to a widget change must not treat it as user input.
    void bulkApplyChanged(bool applying);

private:
    friend struct MainWindowTestAccess;

    void load();
    void saveInternal(bool reportFailure);
    [[nodiscard]] static bool restoreEnabled();
    [[nodiscard]] static bool fileIsUnderstood(const QString &file);

    Ui::MainWindow &m_ui;
    const StateWidgetLists &m_widgets;
    CommandController &m_command;
    HashTypeController &m_hashTypes;
    std::optional<QJsonObject> m_defaults;
    bool m_restored = false;
};

#endif // SESSIONCONTROLLER_H
