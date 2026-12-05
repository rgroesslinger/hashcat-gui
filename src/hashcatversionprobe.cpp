/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "hashcatversionprobe.h"

#include "appconstants.h"

#include <QProcess>
#include <QRegularExpression>
#include <QVersionNumber>
#include <utility>

namespace
{
// hashcat prints e.g. "v8.0.0" or "8.0.1-42-gabcdef". The suffix describes a
// build on top of a release; the three numbers are what decides support.
QString parseVersion(const QString &output)
{
    static const QRegularExpression pattern(QStringLiteral(R"(\bv?(\d+\.\d+\.\d+)\b)"));
    const QRegularExpressionMatch match = pattern.match(output);
    if (!match.hasMatch()) {
        return {};
    }

    const QVersionNumber number = QVersionNumber::fromString(match.captured(1));
    return number.isNull() ? QString() : number.toString();
}
} // namespace

HashcatVersionProbe::HashcatVersionProbe(QObject *parent, Query query)
    : QObject(parent), m_query(std::move(query))
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(AppConstants::Hashcat::VersionProbeDebounceMs);

    connect(&m_debounce, &QTimer::timeout, this, [this] {
        if (m_path.isEmpty()) {
            return;
        }

        const quint64 generation = m_generation;
        m_watcher = std::make_unique<QFutureWatcher<HashcatResult>>(nullptr);
        m_cancel = std::make_shared<std::atomic_bool>(false);

        connect(m_watcher.get(), &QFutureWatcher<HashcatResult>::finished, this,
                [this, generation] {
                    // A third request cancels the watcher, but a query that finished
                    // just before that can still be on its way here.
                    if (generation != m_generation) {
                        return;
                    }

                    const HashcatResult result = m_watcher->result();
                    HashcatVersion answer;
                    if (result.truncated) {
                        answer.text = tr("hashcat returned more output than expected.");
                        emit resultReady(answer);
                        return;
                    }
                    if (result.cancelled || result.timedOut
                        || result.exitStatus != QProcess::NormalExit || result.exitCode != 0) {
                        answer.text = result.standardError.simplified();
                        emit resultReady(answer);
                        return;
                    }

                    answer.ok = true;
                    answer.text = result.standardOutput.simplified();
                    answer.version = parseVersion(result.standardOutput);
                    if (answer.version.isEmpty()) {
                        emit resultReady(answer);
                        return;
                    }

                    const QVersionNumber found = QVersionNumber::fromString(answer.version);
                    const QVersionNumber minimum =
                        QVersionNumber::fromString(QString(AppConstants::Hashcat::MinimumVersion));
                    answer.verdict = found.normalized() >= minimum.normalized()
                                         ? HashcatVersion::Verdict::Compatible
                                         : HashcatVersion::Verdict::TooOld;
                    emit resultReady(answer);
                });

        m_watcher->setFuture(m_query(m_path, QStringList{QString(AppConstants::Hashcat::Version)},
                                     AppConstants::Hashcat::QueryTimeoutMs, m_cancel));
    });
}

HashcatVersionProbe::~HashcatVersionProbe()
{
    shutdown();
}

void HashcatVersionProbe::request(const QString &resolvedPath)
{
    ++m_generation;
    m_path = resolvedPath;
    resetHashcatQuery(m_cancel, m_watcher);
    // Restarting a running timer is enough to settle on the last path typed.
    m_debounce.start();
}

void HashcatVersionProbe::clear()
{
    ++m_generation;
    m_path.clear();
    m_debounce.stop();
    resetHashcatQuery(m_cancel, m_watcher);
}

void HashcatVersionProbe::shutdown()
{
    ++m_generation;
    m_path.clear();
    m_debounce.stop();
    teardownHashcatQuery(m_cancel, m_watcher);
}
