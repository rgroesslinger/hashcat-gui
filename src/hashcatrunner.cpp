/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "hashcatrunner.h"

#include "programdirectory.h"

#include <QElapsedTimer>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <utility>

QString HashcatRunner::uniqueSession(QLatin1StringView prefix)
{
    static std::atomic<quint64> counter{0};
    return QStringLiteral("%1%2-%3").arg(
        QString(prefix), QString::number(QCoreApplication::applicationPid()),
        QString::number(counter.fetch_add(1, std::memory_order_relaxed) + 1));
}

QFuture<HashcatResult> HashcatRunner::execute(const QString &hashcatPath, const QStringList &args,
                                              int timeoutMs, CancelToken cancel)
{
    return executeWithOutputLimit(hashcatPath, args, timeoutMs, std::move(cancel),
                                  AppConstants::Hashcat::QueryOutputLimitBytes);
}

QFuture<HashcatResult> HashcatRunner::executeWithOutputLimit(const QString &hashcatPath,
                                                             const QStringList &args, int timeoutMs,
                                                             CancelToken cancel,
                                                             qsizetype outputLimit)
{
    return QtConcurrent::run([hashcatPath, args, timeoutMs, cancel,
                              outputLimit]() -> HashcatResult {
        HashcatResult result;
        QProcess proc;
        QStringList cmdArgs = args;

        if (hashcatPath.isEmpty()) {
            result.standardError = tr("The hashcat path is not configured.").toUtf8();
            return result;
        }

        const auto cancelled = [&cancel] { return cancel && cancel->load(); };
        // kill() is asynchronous: the wait blocks until the process has
        // actually exited, so the destructor of proc is not left with a
        // process that is still running.
        const auto stop = [&proc] {
            proc.kill();
            // SIGKILL normally lands at once. Keep the old five-second budget
            // as a fallback for a slow or wedged CI host.
            if (!proc.waitForFinished(1000)) {
                proc.waitForFinished(4000);
            }
        };

        if (cancelled()) {
            result.cancelled = true;
            return result;
        }

        // Insert before an existing '--': after it, hashcat reads --quiet as
        // a positional. Current callers use '--' only as a terminator.
        const QString terminator(AppConstants::Hashcat::OptionTerminator);
        const auto endOfOptions = std::ranges::find(cmdArgs, terminator);
        if (endOfOptions == cmdArgs.cend()) {
            cmdArgs << AppConstants::Hashcat::Quiet;
        } else {
            cmdArgs.insert(endOfOptions, AppConstants::Hashcat::Quiet);
        }

        proc.setProgram(hashcatPath);
        proc.setArguments(cmdArgs);
        proc.setWorkingDirectory(ProgramDirectory::forProgram(hashcatPath));

        QByteArray standardOutput;
        QByteArray standardError;
        bool truncated = false;
        const auto appendCapped = [&](QByteArray &target, const QByteArray &chunk) {
            const qsizetype room = std::max<qsizetype>(0, outputLimit - target.size());
            if (chunk.size() > room) {
                truncated = true;
            }
            target.append(chunk.constData(), std::min(chunk.size(), room));
        };
        const auto drain = [&] {
            appendCapped(standardOutput, proc.readAllStandardOutput());
            appendCapped(standardError, proc.readAllStandardError());
        };

        // The deadline covers startup too: a slow start must not pin a pool
        // thread for QProcess's default 30 s.
        constexpr int pollMs = 100;
        QElapsedTimer deadline;
        deadline.start();
        proc.start();

        for (;;) {
            drain();
            if (cancelled()) {
                stop();
                result.cancelled = true;
                return result;
            }
            const qint64 remaining = timeoutMs - deadline.elapsed();
            if (remaining <= 0) {
                stop();
                result.timedOut = true;
                result.standardError = tr("hashcat timed out\n%1").arg(proc.errorString()).toUtf8();
                return result;
            }
            if (proc.waitForStarted(static_cast<int>(std::min<qint64>(remaining, pollMs)))) {
                break;
            }
            if (proc.error() != QProcess::Timedout) {
                result.standardError =
                    tr("Failed to start hashcat\n%1").arg(proc.errorString()).toUtf8();
                return result;
            }
        }

        // The same loop then waits for the process to finish.
        for (;;) {
            drain();
            if (cancelled()) {
                stop();
                result.cancelled = true;
                return result;
            }
            const qint64 remaining = timeoutMs - deadline.elapsed();
            if (remaining <= 0) {
                stop();
                result.timedOut = true;
                result.standardError = tr("hashcat timed out\n%1").arg(proc.errorString()).toUtf8();
                return result;
            }
            if (proc.waitForFinished(static_cast<int>(std::min<qint64>(remaining, pollMs)))) {
                break;
            }
            // A crash is reported by waitForFinished() itself; a false return
            // with another error is a process error, so name the actual cause.
            if (proc.error() != QProcess::Timedout) {
                stop();
                result.standardError =
                    tr("hashcat failed to run\n%1").arg(proc.errorString()).toUtf8();
                return result;
            }
        }

        result.exitStatus = proc.exitStatus();
        result.exitCode = proc.exitCode();
        drain();
        // QProcess hands back raw bytes; hashcat speaks UTF-8, so decode them
        // as such rather than through the conversion this project compiles without.
        result.standardOutput = standardOutput;
        result.standardError = standardError;
        result.truncated = truncated;

        return result;
    });
}
