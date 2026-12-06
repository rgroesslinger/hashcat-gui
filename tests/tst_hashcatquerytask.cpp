/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "hashcatquerytask.h"
#include "testenvironment.h"

#include <QList>
#include <QThread>
#include <QtConcurrent/QtConcurrentRun>

namespace
{
HashcatQueryTask::Query cannedQuery(const QString &text, int delayMs = 0)
{
    return [text, delayMs](const QString &, const QStringList &, int,
                           const HashcatRunner::CancelToken &token) {
        return QtConcurrent::run([text, delayMs, token] {
            if (delayMs > 0) {
                QThread::msleep(delayMs);
            }
            HashcatResult result;
            if (token && token->load()) {
                result.cancelled = true;
            } else {
                result.exitStatus = QProcess::NormalExit;
                result.exitCode = 0;
                result.standardOutput = text.toUtf8();
            }
            return result;
        });
    };
}
} // namespace

class TestHashcatQueryTask : public QObject
{
    Q_OBJECT

private slots:
    void deliversTheResult();
    void restartDropsTheOlderResult();
    void startFromFinishedDeliversTheNextResult();
    void cancelDeliversACancelledResult();
    void invalidateDropsTheResult();
};

void TestHashcatQueryTask::deliversTheResult()
{
    HashcatQueryTask task(nullptr, cannedQuery(QStringLiteral("answer")));
    QList<HashcatResult> results;
    connect(&task, &HashcatQueryTask::finished, this,
            [&results](const HashcatResult &result) { results << result; });

    task.start(QStringLiteral("hashcat"), {}, 5000);
    QTRY_COMPARE_WITH_TIMEOUT(results.size(), 1, 5000);
    QCOMPARE(results.first().outputText(), QStringLiteral("answer"));
    QVERIFY(!task.isRunning());
}

void TestHashcatQueryTask::restartDropsTheOlderResult()
{
    HashcatQueryTask task(nullptr, [](const QString &, const QStringList &args, int,
                                      const HashcatRunner::CancelToken &token) {
        const bool old = args.contains(QStringLiteral("old"));
        return QtConcurrent::run([old, token] {
            if (old) {
                QThread::msleep(200);
            }
            HashcatResult result;
            if (token && token->load()) {
                result.cancelled = true;
                return result;
            }
            result.exitStatus = QProcess::NormalExit;
            result.exitCode = 0;
            result.standardOutput = old ? QByteArrayLiteral("old") : QByteArrayLiteral("new");
            return result;
        });
    });
    QList<HashcatResult> results;
    connect(&task, &HashcatQueryTask::finished, this,
            [&results](const HashcatResult &result) { results << result; });

    task.start(QStringLiteral("hashcat"), {QStringLiteral("old")}, 5000);
    QTest::qWait(20);
    task.start(QStringLiteral("hashcat"), {QStringLiteral("new")}, 5000);

    QTRY_COMPARE_WITH_TIMEOUT(results.size(), 1, 5000);
    QCOMPARE(results.first().outputText(), QStringLiteral("new"));
    QTest::qWait(300);
    QCOMPARE(results.size(), 1);
}

void TestHashcatQueryTask::startFromFinishedDeliversTheNextResult()
{
    // A distinct answer per invocation: a start() that replayed the previous
    // result instead of running the query would show the same text twice.
    int calls = 0;
    HashcatQueryTask task(nullptr, [&calls](const QString &, const QStringList &, int,
                                            const HashcatRunner::CancelToken &) {
        const QString answer = QString::number(++calls);
        return QtConcurrent::run([answer] {
            HashcatResult result;
            result.exitStatus = QProcess::NormalExit;
            result.exitCode = 0;
            result.standardOutput = answer.toUtf8();
            return result;
        });
    });
    QList<HashcatResult> results;
    connect(&task, &HashcatQueryTask::finished, this,
            [&task, &results](const HashcatResult &result) {
                results << result;
                if (results.size() == 1) {
                    task.start(QStringLiteral("hashcat"), {}, 5000);
                }
            });

    task.start(QStringLiteral("hashcat"), {}, 5000);
    QTRY_COMPARE_WITH_TIMEOUT(results.size(), 2, 5000);
    QCOMPARE(results.at(0).outputText(), QStringLiteral("1"));
    QCOMPARE(results.at(1).outputText(), QStringLiteral("2"));
}

void TestHashcatQueryTask::cancelDeliversACancelledResult()
{
    HashcatQueryTask task(nullptr, cannedQuery(QStringLiteral("late"), 100));
    QList<HashcatResult> results;
    connect(&task, &HashcatQueryTask::finished, this,
            [&results](const HashcatResult &result) { results << result; });

    task.start(QStringLiteral("hashcat"), {}, 5000);
    task.cancel();
    QTRY_COMPARE_WITH_TIMEOUT(results.size(), 1, 5000);
    QVERIFY(results.first().cancelled);
}

void TestHashcatQueryTask::invalidateDropsTheResult()
{
    HashcatQueryTask task(nullptr, cannedQuery(QStringLiteral("late"), 100));
    QList<HashcatResult> results;
    connect(&task, &HashcatQueryTask::finished, this,
            [&results](const HashcatResult &result) { results << result; });

    task.start(QStringLiteral("hashcat"), {}, 5000);
    task.invalidate();
    QTest::qWait(300);
    QVERIFY(results.isEmpty());
    QVERIFY(!task.isRunning());
}

int main(int argc, char *argv[])
{
    TestHashcatQueryTask test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_hashcatquerytask.moc"
