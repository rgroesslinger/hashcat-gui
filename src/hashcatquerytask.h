/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef HASHCATQUERYTASK_H
#define HASHCATQUERYTASK_H

#include "hashcatrunner.h"

#include <QFutureWatcher>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <memory>

// One reusable asynchronous hashcat query: watcher, cancel token, generation
// guard and bounded teardown in one place. A new start supersedes earlier
// queries; invalidate() drops their replies without starting another.
class HashcatQueryTask : public QObject
{
    Q_OBJECT

public:
    using Query = HashcatRunner::Query;

    explicit HashcatQueryTask(QObject *parent = nullptr, Query query = HashcatRunner::execute);
    ~HashcatQueryTask() override;

    HashcatQueryTask(const HashcatQueryTask &) = delete;
    HashcatQueryTask &operator=(const HashcatQueryTask &) = delete;
    HashcatQueryTask(HashcatQueryTask &&) = delete;
    HashcatQueryTask &operator=(HashcatQueryTask &&) = delete;

    void start(const QString &program, const QStringList &args, int timeoutMs);
    void cancel();
    void invalidate();
    void stop();
    [[nodiscard]] bool isRunning() const;

signals:
    void finished(const HashcatResult &result);

private:
    struct Run {
        QFutureWatcher<HashcatResult> *watcher = nullptr;
        HashcatRunner::CancelToken cancel;
        quint64 generation = 0;
    };

    Query m_query;
    QList<Run> m_runs;
    quint64 m_generation = 0;
};

#endif // HASHCATQUERYTASK_H
