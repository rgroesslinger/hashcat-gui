/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "hashtypeloader.h"

#include "appconstants.h"
#include "hashcatinfoparser.h"

HashTypeLoader::HashTypeLoader(QObject *parent, Query query)
    : QObject(parent), m_task(nullptr, std::move(query))
{
    connect(&m_task, &HashcatQueryTask::finished, this, [this](const HashcatResult &result) {
        if (result.truncated) {
            HashTypeFailure failure;
            failure.kind = HashTypeFailure::Kind::ProcessFailed;
            failure.detail = tr("hashcat returned more output than expected.");
            setLoading(false);
            emit failed(failure);
            return;
        }
        if (result.exitStatus != QProcess::NormalExit || result.exitCode != 0) {
            HashTypeFailure failure;
            failure.kind = result.timedOut ? HashTypeFailure::Kind::Timeout
                                           : HashTypeFailure::Kind::ProcessFailed;
            failure.detail = result.standardError;
            setLoading(false);
            emit failed(failure);
            return;
        }

        QMap<quint32, QString> parsed;
        QString error;
        if (!HashcatInfoParser::parseExampleHashes(result.standardOutput, parsed, &error)) {
            setLoading(false);
            emit failed({HashTypeFailure::Kind::Unparseable, error});
            return;
        }
        // Stay busy through the parse; consumers run with the list ready.
        setLoading(false);
        emit loaded(parsed);
    });
}

HashTypeLoader::~HashTypeLoader() = default;

void HashTypeLoader::reload(const QString &hashcatPath)
{
    m_queriedHashcatPath = hashcatPath;

    if (hashcatPath.isEmpty()) {
        // No query: the list no longer comes from any path.
        m_task.invalidate();
        setLoading(false);
        return;
    }

    setLoading(true);
    // Own session: probes would otherwise collide on hashcat's pidfile.
    QStringList args;
    args << AppConstants::Hashcat::ExampleHashes << AppConstants::Hashcat::MachineReadable
         << AppConstants::Hashcat::LogfileDisable
         << QStringLiteral("--session=%1")
                .arg(HashcatRunner::uniqueSession(AppConstants::Hashcat::HashTypeSessionPrefix));
    m_task.start(hashcatPath, args, AppConstants::Hashcat::QueryTimeoutMs);
}

void HashTypeLoader::setLoading(bool loading)
{
    if (m_loading == loading) {
        return;
    }
    m_loading = loading;
    emit loadingChanged(m_loading);
}
