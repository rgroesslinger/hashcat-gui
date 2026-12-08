/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "potfileparser.h"
#include "testenvironment.h"

#include <QByteArray>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

#include <atomic>
#include <memory>
#include <thread>

using TestEnvironment::writeFile;

namespace
{

QByteArray goldenPotfile()
{
    return QByteArrayLiteral("hash-one:plain-one\n"
                             "salted-hash:salt:plain-two\n"
                             "hash-three:$HEX[68653a6c6c6f]\n"
                             "hash-four:\n"
                             "hash-five:$HCENC$1$key$cipher\n"
                             "hash-one:plain-one\n"
                             "not-a-record\n"
                             "hash-six:plain-six");
}

// Parks the parse at its midpoint until the canceler has set the token, so
// the next per-line check must see it regardless of thread scheduling.
struct MidFileCancel {
    std::atomic_int lines{0};
    std::atomic_bool delivered{false};
};

MidFileCancel &midFileCancelState()
{
    static MidFileCancel state;
    return state;
}

PotfileParser::LineFingerprint pauseAtMidFile(const QByteArray &line)
{
    MidFileCancel &state = midFileCancelState();
    if (state.lines.fetch_add(1, std::memory_order_relaxed) == 1000) {
        while (!state.delivered.load(std::memory_order_acquire)) {
            std::this_thread::yield();
        }
    }
    return PotfileParser::LineFingerprint::of(line);
}

// Two different lines with the same first fingerprint and different second
// fingerprints, fed through the real parser's duplicate decision.
PotfileParser::LineFingerprint collisionFingerprint(const QByteArray &line)
{
    if (line.startsWith(QByteArrayLiteral("collision-one"))) {
        return {41, 1};
    }
    if (line.startsWith(QByteArrayLiteral("collision-two"))) {
        return {41, 2};
    }
    return PotfileParser::LineFingerprint::of(line);
}

} // namespace

class TestPotfileParser : public QObject
{
    Q_OBJECT

private slots:
    void parsesTheGoldenPotfile();
    void keepsNonUtf8HexEscapeLiteral();
    void aCustomSeparatorSplitsAtTheLastSeparator();
    void capsRetainedEntriesButKeepsTheCounts();
    void anUnterminatedFinalLineIsSkipped();
    void aMissingFileIsAnError();
    void anEmptyFileIsAnEmptyResult();
    void aCanceledParseStopsBeforeReading();
    void aCanceledParseStopsMidFile();
    void anOverlongLineIsMalformedAndSkipped();
    void aCanceledParseStopsInsideAnOverlongLine();
    void aMatchingFirstFingerprintAloneIsNotADuplicate();
    void duplicateTrackingIsBounded();
};

void TestPotfileParser::parsesTheGoldenPotfile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("hashcat.potfile"));
    QVERIFY(writeFile(path, goldenPotfile()));

    const PotfileParser::Result result = PotfileParser::parseFile(path);
    QVERIFY(result.error.isEmpty());
    QVERIFY(!result.canceled);
    QCOMPARE(result.totalCount, 6);
    QCOMPARE(result.malformedCount, 1);
    QCOMPARE(result.encryptedCount, 1);
    QCOMPARE(result.noPasswordCount, 1);
    QCOMPARE(result.duplicateCount, 1);
    QCOMPARE(result.truncatedCount, 1);
    QCOMPARE(result.entries.size(), 6);

    QCOMPARE(result.entries.at(0).hash, QStringLiteral("hash-one"));
    QCOMPARE(result.entries.at(0).plain, QStringLiteral("plain-one"));
    QCOMPARE(result.entries.at(0).lineNumber, 1);
    QVERIFY(!result.entries.at(0).duplicate);

    QCOMPARE(result.entries.at(1).hash, QStringLiteral("salted-hash:salt"));
    QCOMPARE(result.entries.at(1).plain, QStringLiteral("plain-two"));

    QCOMPARE(result.entries.at(2).plain, QStringLiteral("he:llo"));

    QCOMPARE(result.entries.at(3).plain, QString());
    QVERIFY(result.entries.at(3).emptyPlain);

    QCOMPARE(result.entries.at(4).plain, QStringLiteral("$HCENC$1$key$cipher"));
    QVERIFY(result.entries.at(4).encrypted);

    QCOMPARE(result.entries.at(5).lineNumber, 6);
    QVERIFY(result.entries.at(5).duplicate);
}

void TestPotfileParser::keepsNonUtf8HexEscapeLiteral()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("binary.potfile"));
    QVERIFY(writeFile(path, QByteArrayLiteral("hash:$HEX[ff]\n")));

    const PotfileParser::Result result = PotfileParser::parseFile(path);
    QCOMPARE(result.entries.size(), 1);
    QCOMPARE(result.entries.at(0).plain, QStringLiteral("$HEX[ff]"));
}

void TestPotfileParser::aCustomSeparatorSplitsAtTheLastSeparator()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("custom.potfile"));
    QVERIFY(writeFile(path, QByteArrayLiteral("hash;plain;with:colons\n")));

    const PotfileParser::Result result =
        PotfileParser::parseFile(path, AppConstants::Hashcat::PotfileMaxEntries, QLatin1Char(';'));
    QCOMPARE(result.totalCount, 1);
    QCOMPARE(result.entries.size(), 1);
    QCOMPARE(result.entries.at(0).hash, QStringLiteral("hash;plain"));
    QCOMPARE(result.entries.at(0).plain, QStringLiteral("with:colons"));
}

void TestPotfileParser::capsRetainedEntriesButKeepsTheCounts()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("capped.potfile"));
    QVERIFY(writeFile(path, QByteArrayLiteral("one:a\n"
                                              "two:b\n"
                                              "three:c\n")));

    const PotfileParser::Result result = PotfileParser::parseFile(path, 2);
    QCOMPARE(result.totalCount, 3);
    QCOMPARE(result.entries.size(), 2);
    QCOMPARE(result.entries.at(0).hash, QStringLiteral("one"));
    QCOMPARE(result.entries.at(1).hash, QStringLiteral("two"));
}

void TestPotfileParser::anUnterminatedFinalLineIsSkipped()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("truncated.potfile"));
    QVERIFY(writeFile(path, QByteArrayLiteral("one:plain\n"
                                              "two:partial")));

    const PotfileParser::Result result = PotfileParser::parseFile(path);
    QCOMPARE(result.totalCount, 1);
    QCOMPARE(result.truncatedCount, 1);
    QCOMPARE(result.entries.size(), 1);
    QCOMPARE(result.entries.at(0).hash, QStringLiteral("one"));
}

void TestPotfileParser::aMissingFileIsAnError()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("missing.potfile"));

    const PotfileParser::Result result = PotfileParser::parseFile(path);
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.entries.isEmpty());
    QVERIFY(!QFile::exists(path));
}

void TestPotfileParser::anEmptyFileIsAnEmptyResult()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("empty.potfile"));
    QVERIFY(writeFile(path, QByteArray()));

    const PotfileParser::Result result = PotfileParser::parseFile(path);
    QVERIFY(result.error.isEmpty());
    QCOMPARE(result.totalCount, 0);
    QCOMPARE(result.entries.size(), 0);
}

void TestPotfileParser::aMatchingFirstFingerprintAloneIsNotADuplicate()
{
    // Collision regression: the parser must use both fingerprints, so a shared
    // first fingerprint with a different second one is not a duplicate.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("collision.potfile"));
    QVERIFY(writeFile(path, QByteArrayLiteral("collision-one:plain-one\n"
                                              "collision-two:plain-two\n")));

    const PotfileParser::Result result = PotfileParser::parseFile(
        path, AppConstants::Hashcat::PotfileMaxEntries,
        AppConstants::Hashcat::PotfileMaxFingerprints, QLatin1Char(':'), {}, collisionFingerprint);

    QCOMPARE(result.totalCount, 2);
    QCOMPARE(result.entries.size(), 2);
    QVERIFY(!result.entries.at(0).duplicate);
    QVERIFY(!result.entries.at(1).duplicate);
    QCOMPARE(result.duplicateCount, 0);
}

// The duplicate detector is bounded: past a configurable fingerprint cap a
// repeated line can no longer be recognized, so the count is a lower bound
// while every total stays exact.
void TestPotfileParser::duplicateTrackingIsBounded()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("large.potfile"));
    QVERIFY(writeFile(path, QByteArrayLiteral("hash-a:one\n"
                                              "hash-b:two\n"
                                              "hash-c:three\n"
                                              "hash-d:four\n"
                                              "hash-a:one\n")));

    const PotfileParser::Result bounded =
        PotfileParser::parseFile(path, AppConstants::Hashcat::PotfileMaxEntries, 2,
                                 QLatin1Char(':'), {}, PotfileParser::LineFingerprint::of);

    QCOMPARE(bounded.totalCount, 5);
    QCOMPARE(bounded.duplicateCount, 1); // hash-a was tracked before the cap
    QVERIFY(!bounded.duplicateCountComplete);
    QVERIFY(bounded.entries.at(4).duplicate);

    const PotfileParser::Result complete =
        PotfileParser::parseFile(path, AppConstants::Hashcat::PotfileMaxEntries,
                                 AppConstants::Hashcat::PotfileMaxFingerprints, QLatin1Char(':'),
                                 {}, PotfileParser::LineFingerprint::of);
    QCOMPARE(complete.duplicateCount, 1);
    QVERIFY(complete.duplicateCountComplete);
}

void TestPotfileParser::aCanceledParseStopsBeforeReading()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("hashcat.potfile"));
    QVERIFY(writeFile(path, goldenPotfile()));

    auto cancel = std::make_shared<std::atomic_bool>(true);
    const PotfileParser::Result result = PotfileParser::parseFile(
        path, AppConstants::Hashcat::PotfileMaxEntries, QLatin1Char(':'), cancel);
    QVERIFY(result.canceled);
    QVERIFY(result.entries.isEmpty());
}

// The token is re-read per line: a cancel that arrives while the file is being
// read has to stop it, not only one that was set before it started.
void TestPotfileParser::aCanceledParseStopsMidFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("hashcat.potfile"));

    const int lines = 200000;
    QByteArray content;
    for (int i = 0; i < lines; ++i) {
        content +=
            QByteArrayLiteral("hash-") + QByteArray::number(i) + QByteArrayLiteral(":plain\n");
    }
    QVERIFY(writeFile(path, content));

    auto cancel = std::make_shared<std::atomic_bool>(false);
    midFileCancelState().lines.store(0);
    midFileCancelState().delivered.store(false);
    // The parse runs here and the cancel arrives from another thread while it
    // is in the loop; a token set before the call is the other test.
    std::thread canceler([cancel] {
        while (midFileCancelState().lines.load(std::memory_order_relaxed) <= 1000) {
            std::this_thread::yield();
        }
        cancel->store(true);
        midFileCancelState().delivered.store(true, std::memory_order_release);
    });
    const PotfileParser::Result result = PotfileParser::parseFile(
        path, AppConstants::Hashcat::PotfileMaxEntries,
        AppConstants::Hashcat::PotfileMaxFingerprints, QLatin1Char(':'), cancel, pauseAtMidFile);
    canceler.join();

    QVERIFY(result.canceled);
    QVERIFY(result.totalCount > 0);
    QVERIFY(result.totalCount < lines);
}

// A line past the cap is not read whole: it is malformed, and the next line
// still parses.
void TestPotfileParser::anOverlongLineIsMalformedAndSkipped()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("hashcat.potfile"));

    QByteArray content = QByteArrayLiteral("hash-before:one\n");
    content += QByteArray(AppConstants::Hashcat::PotfileMaxLineBytes + 16, 'x');
    content += QByteArrayLiteral("\nhash-after:plain\n");
    QVERIFY(writeFile(path, content));

    const PotfileParser::Result result = PotfileParser::parseFile(path);
    QVERIFY(result.error.isEmpty());
    QCOMPARE(result.totalCount, 2);
    QCOMPARE(result.malformedCount, 1);
    QCOMPARE(result.truncatedCount, 0);
    QCOMPARE(result.entries.size(), 2);
    QCOMPARE(result.entries.at(0).hash, QStringLiteral("hash-before"));
    QCOMPARE(result.entries.at(1).hash, QStringLiteral("hash-after"));
}

// The token is re-read while the rest of an overlong line is discarded, so a
// cancel stays observable even when there is no newline to reach.
void TestPotfileParser::aCanceledParseStopsInsideAnOverlongLine()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("hashcat.potfile"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QVERIFY(file.write(QByteArrayLiteral("hash-before:one\n")) > 0);
    const QByteArray chunk(AppConstants::Hashcat::PotfileMaxLineBytes, 'x');
    for (int i = 0; i < 32; ++i) {
        QVERIFY(file.write(chunk) == chunk.size());
    }
    QVERIFY(file.write(QByteArrayLiteral("\nhash-after:plain\n")) > 0);
    file.close();

    auto cancel = std::make_shared<std::atomic_bool>(false);
    std::thread canceler([cancel] {
        QThread::msleep(1);
        cancel->store(true);
    });
    const PotfileParser::Result result = PotfileParser::parseFile(
        path, AppConstants::Hashcat::PotfileMaxEntries, QLatin1Char(':'), cancel);
    canceler.join();

    QVERIFY(result.canceled);
    QCOMPARE(result.totalCount, 1);
}

int main(int argc, char *argv[])
{
    TestPotfileParser test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_potfileparser.moc"
