/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "sessioncontroller.h"

#include "appconstants.h"
#include "commandcontroller.h"
#include "fileutils.h"
#include "hashtypecontroller.h"
#include "sessiontransfer.h"
#include "settingsmanager.h"
#include "ui_mainwindow.h"
#include "widgetstateserializer.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>

SessionController::SessionController(Ui::MainWindow &ui, const StateWidgetLists &widgets,
                                     CommandController &command, HashTypeController &hashTypes,
                                     QObject *parent)
    : QObject(parent), m_ui(ui), m_widgets(widgets), m_command(command), m_hashTypes(hashTypes)
{
}

void SessionController::captureDefaults()
{
    m_defaults = SessionTransfer::toDocument(m_widgets);
}

void SessionController::restore()
{
    if (m_restored) {
        return;
    }
    m_restored = true;
    load();
}

void SessionController::load()
{
    if (!restoreEnabled()) {
        return;
    }

    const QString file = sessionFile();
    const QString recovered = file + QString(AppConstants::Files::SessionRecoverySuffix);
    if (!QFile::exists(file)) {
        // The stored file may have been moved aside after a blocked save; the
        // recovered run is then the only session left.
        if (QFile::exists(recovered)) {
            emit recoveredSessionRequested(recovered);
        }
        return;
    }

    const StateFile::Document document = StateFile::readDocument(
        file, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
    if (document.status == StateFile::Status::Unreadable
        || document.status == StateFile::Status::Newer) {
        emit recoveryRequested(
            file,
            document.status == StateFile::Status::Unreadable
                ? tr("The session file could not be read, so the session was not restored.\n\n%1")
                      .arg(document.error)
                : SessionTransfer::newerSessionNote(document.version));
        // The stored file blocks the next save, so an earlier blocked save may
        // have left its run next to it.
        if (QFile::exists(recovered)) {
            emit recoveredSessionRequested(recovered);
        }
        return;
    }

    const QStringList notes = applyDocument(document);
    if (!notes.isEmpty()) {
        emit warningRequested(tr("Session warning"), notes.join(QLatin1Char('\n')));
    }
}

QStringList SessionController::applyDocument(const StateFile::Document &document)
{
    emit bulkApplyChanged(true);

    QStringList ignoredWidgets{AppConstants::Files::PreviewWidget,
                               QStringLiteral("comboBox_hash_type")};
    for (const QLatin1StringView &retired : AppConstants::Sessions::RetiredWidgetNames) {
        ignoredWidgets.append(QString(retired));
    }

    QStringList notes;
    {
        const CommandController::Silence silence(m_command);
        notes = SessionTransfer::applyToWidgets(document, m_widgets, ignoredWidgets);
        const QString problem = m_hashTypes.restoreFromSession(document.values);
        if (!problem.isEmpty()) {
            notes << problem;
        }
    }
    emit bulkApplyChanged(false);
    m_command.rebuild();
    return notes;
}

QJsonObject SessionController::values()
{
    QJsonObject values = SessionTransfer::toDocument(m_widgets);
    if (m_hashTypes.hasPending()) {
        values.insert(QStringLiteral("comboBox_hash_type"), m_hashTypes.pendingId());
    }
    return values;
}

bool SessionController::resetToDefaults()
{
    if (!m_defaults.has_value()) {
        return false;
    }

    emit bulkApplyChanged(true);
    {
        const CommandController::Silence silence(m_command);
        WidgetStateSerializer::applyToWidgets(m_defaults.value_or(QJsonObject{}), m_widgets,
                                              {AppConstants::Files::PreviewWidget});
        m_hashTypes.setPendingId(-1);
        m_ui.comboBox_hash_type->setCurrentIndex(0);
    }
    emit bulkApplyChanged(false);
    m_command.rebuild();
    return true;
}

void SessionController::save()
{
    saveInternal(true);
}

void SessionController::saveAtShutdown()
{
    saveInternal(false);
}

void SessionController::saveInternal(bool reportFailure)
{
    if (!restoreEnabled()) {
        // A preference must not delete data: the stored session stays for the
        // moment the user turns restoring back on.
        return;
    }

    if (!m_restored) {
        return;
    }

    const QString file = sessionFile();
    // A typed mode counts as selected before the session stores it.
    m_hashTypes.commitEditor();

    if (QFile::exists(file) && !fileIsUnderstood(file)) {
        // The stored file may belong to a newer version or be damaged; it is
        // left alone, but the run is not dropped with it.
        const QString recovered = file + QString(AppConstants::Files::SessionRecoverySuffix);
        QDir().mkpath(QFileInfo(file).absolutePath());
        // The slot holds the run of an earlier save - restored, declined, or
        // left behind by a failed rename. Whatever its version, it is renamed
        // aside rather than written over.
        if (QFile::exists(recovered)) {
            const QString backup = uniqueBackupPath(recovered);
            if (!QFile::rename(recovered, backup)) {
                const QString error =
                    tr("The recovered session could not be moved to:\n%1").arg(backup);
                if (reportFailure) {
                    emit warningRequested(tr("Save failed"), error);
                } else {
                    qWarning().noquote() << error;
                }
                return;
            }
        }
        QString error;
        if (!StateFile::write(recovered, AppConstants::FileSections::Session,
                              AppConstants::Sessions::Version, values(), &error)) {
            if (reportFailure) {
                emit warningRequested(tr("Save failed"), error);
            } else {
                qWarning().noquote() << error;
            }
            return;
        }
        const QString note =
            tr("The stored session file cannot be used, so this session was saved to:\n%1\n\n"
               "Move the old file aside to save to\n%2 again.")
                .arg(recovered, file);
        if (reportFailure) {
            emit warningRequested(tr("Session saved elsewhere"), note);
        } else {
            // The shutdown save stays non-modal; the file above holds the run.
            qWarning().noquote() << note;
        }
        return;
    }

    QDir().mkpath(QFileInfo(file).absolutePath());

    QString error;
    if (!StateFile::write(file, AppConstants::FileSections::Session,
                          AppConstants::Sessions::Version, values(), &error)) {
        if (reportFailure) {
            emit warningRequested(tr("Save failed"), error);
        } else {
            qWarning().noquote() << error;
        }
    }
}

QString SessionController::sessionFile() const
{
    return StateFile::sessionFilePath();
}

bool SessionController::restoreEnabled()
{
    return SettingsManager::instance().getKey<bool>(
        AppConstants::SettingsKeys::RestoreSession,
        AppConstants::SettingsKeys::defaultOf<bool>(AppConstants::SettingsKeys::RestoreSession));
}

bool SessionController::fileIsUnderstood(const QString &file)
{
    const StateFile::Document document = StateFile::readDocument(
        file, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
    return document.status != StateFile::Status::Unreadable
           && document.status != StateFile::Status::Newer;
}
