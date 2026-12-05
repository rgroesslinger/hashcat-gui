/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "hashcatquerytask.h"

#include <algorithm>
#include <utility>

HashcatQueryTask::HashcatQueryTask(QObject *parent, Query query)
    : QObject(parent), m_query(std::move(query))
{
}

HashcatQueryTask::~HashcatQueryTask()
{
    stop();
}

void HashcatQueryTask::start(const QString &program, const QStringList &args, int timeoutMs)
{
    ++m_generation;
    for (Run &run : m_runs) {
        if (run.cancel) {
            run.cancel->store(true);
        }
    }

    Run run;
    run.generation = m_generation;
    run.cancel = std::make_shared<std::atomic_bool>(false);
    run.watcher = new QFutureWatcher<HashcatResult>(this);
    m_runs.append(run);

    auto *watcher = run.watcher;
    connect(watcher, &QFutureWatcher<HashcatResult>::finished, this, [this, watcher] {
        for (qsizetype i = 0; i < m_runs.size(); ++i) {
            if (m_runs.at(i).watcher != watcher) {
                continue;
            }
            const Run finishedRun = m_runs.takeAt(i);
            const HashcatResult result = watcher->result();
            // A handler may start the next query; deleteLater keeps this
            // watcher alive until its signal has returned.
            watcher->deleteLater();
            if (finishedRun.generation == m_generation) {
                emit finished(result);
            }
            return;
        }
    });

    watcher->setFuture(m_query(program, args, timeoutMs, run.cancel));
}

void HashcatQueryTask::cancel()
{
    for (Run &run : m_runs) {
        if (run.cancel) {
            run.cancel->store(true);
        }
    }
}

void HashcatQueryTask::invalidate()
{
    ++m_generation;
    cancel();
}

void HashcatQueryTask::stop()
{
    ++m_generation;
    for (Run &run : m_runs) {
        if (run.cancel) {
            run.cancel->store(true);
        }
    }
    for (Run &run : m_runs) {
        waitForHashcatQuery(run.watcher);
        run.watcher->deleteLater();
    }
    m_runs.clear();
}

bool HashcatQueryTask::isRunning() const
{
    return std::ranges::any_of(m_runs,
                               [this](const Run &run) { return run.generation == m_generation; });
}
