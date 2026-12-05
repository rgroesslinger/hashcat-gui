/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef HASHCATVERSIONPROBE_H
#define HASHCATVERSIONPROBE_H

#include "hashcatrunner.h"

#include <QFutureWatcher>
#include <QMetaType>
#include <QObject>
#include <QString>
#include <QTimer>
#include <memory>

// What one --version query found: the settings dialog reads the verdict, the
// about dialog shows the text.
struct HashcatVersion {
    enum class Verdict : quint8 {
        Unknown, // no usable answer: say nothing about compatibility
        Compatible,
        TooOld,
    };

    Verdict verdict = Verdict::Unknown;
    // The release the answer names, "x.y.z"; empty when it had none.
    QString version;
    // hashcat's stdout when the query ran, its stderr when it did not.
    QString text;
    // The process exited normally with code 0.
    bool ok = false;
};

Q_DECLARE_METATYPE(HashcatVersion)

// Compares the configured hashcat with the release this GUI targets. The
// --version query runs off the GUI thread and is injectable for tests.
class HashcatVersionProbe : public QObject
{
    Q_OBJECT

public:
    using Query = HashcatRunner::Query;

    explicit HashcatVersionProbe(QObject *parent = nullptr, Query query = HashcatRunner::execute);
    ~HashcatVersionProbe() override;

    HashcatVersionProbe(const HashcatVersionProbe &) = delete;
    HashcatVersionProbe &operator=(const HashcatVersionProbe &) = delete;
    HashcatVersionProbe(HashcatVersionProbe &&) = delete;
    HashcatVersionProbe &operator=(HashcatVersionProbe &&) = delete;

    // Restarts the timer for an already resolved path. Only the last request
    // can produce a verdict; a superseded process is killed when it is replaced.
    void request(const QString &resolvedPath);

    // Drops a pending query and any verdict it could still report.
    void clear();

    // Destructor-time cancel: waits briefly for the query to finish.
    void shutdown();

signals:
    void resultReady(const HashcatVersion &result);

private:
    Query m_query;
    QString m_path;
    QTimer m_debounce;
    HashcatRunner::CancelToken m_cancel;
    std::unique_ptr<QFutureWatcher<HashcatResult>> m_watcher;
    quint64 m_generation = 0;
};

#endif // HASHCATVERSIONPROBE_H
