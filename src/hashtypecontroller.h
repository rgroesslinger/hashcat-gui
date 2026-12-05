/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef HASHTYPECONTROLLER_H
#define HASHTYPECONTROLLER_H

#include "hashcatenvironment.h"
#include "hashtypeloader.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

namespace Ui
{
class MainWindow;
}

struct MainWindowTestAccess;

class CommandController;

// The hash type combo and the asynchronous query behind it: loading, the
// pending id a session can name before the list exists, and the retry after a
// failed refresh.
class HashTypeController : public QObject
{
    Q_OBJECT

public:
    HashTypeController(Ui::MainWindow &ui, CommandController &command, QObject *parent = nullptr,
                       HashcatEnvironment environment = HashcatEnvironment::fromSettings());

    void reload(const QString &fileMenuLabel, const QString &settingsMenuLabel);
    [[nodiscard]] bool shouldReload() const;
    void editingFinished();
    // Resolve whatever the editable combo currently holds: a full item, an
    // id, or a unique mode name. An unmatched text reverts to the selection.
    void commitEditor();

    [[nodiscard]] bool hasPending() const;
    [[nodiscard]] int pendingId() const;
    void setPendingId(int id);

    // The hash type a session names, queued while the list is missing.
    QString restoreFromSession(const QJsonObject &values);
    // Applies the pending id, or fallbackId when the session named none.
    QString applyPending(int fallbackId, bool fromSession);

    [[nodiscard]] bool isLoading() const;
    [[nodiscard]] bool hasLoadedPath() const;

signals:
    void busyChanged(bool busy);
    void warningRequested(const QString &title, const QString &text, bool richText);

private:
    friend struct MainWindowTestAccess;

    void addAutoDetect();
    void reset();
    [[nodiscard]] int itemForTypedText(const QString &text) const;

    Ui::MainWindow &m_ui;
    CommandController &m_command;
    HashcatEnvironment m_environment;
    HashTypeLoader m_loader;
    QString m_baseToolTip;
    QString m_path;
    int m_pendingId = -1;
    bool m_needsRetry = false;
};

#endif // HASHTYPECONTROLLER_H
