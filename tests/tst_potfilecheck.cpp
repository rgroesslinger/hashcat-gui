/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "hashcatquerytesthelpers.h"
#include "potfilecheck.h"
#include "potfilequery.h"
#include "potfiletesthelpers.h"
#include "testenvironment.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QtConcurrent/QtConcurrentRun>
#ifndef Q_OS_WIN
#include <sys/stat.h>
#endif

namespace
{

PotfileQueryInput input()
{
    PotfileQueryInput value;
    value.hashInput = QStringLiteral("5d41402abc4b2a76b9719d911017c592");
    value.parse.hashType = 0;
    return value;
}

HashcatQuery queryFrom(const HashcatResult &show, const HashcatResult &left,
                       QList<QStringList> *args = nullptr, QList<int> *timeouts = nullptr)
{
    return [show, left, args, timeouts](const QString &, const QStringList &used, int timeout,
                                        const HashcatRunner::CancelToken &) {
        if (args) {
            args->append(used);
        }
        if (timeouts) {
            timeouts->append(timeout);
        }
        const bool isLeft = used.contains(QStringLiteral("--left"));
        return QtConcurrent::run([show, left, isLeft] { return isLeft ? left : show; });
    };
}

// The warning block hashcat 8.1.0 prints when an input line fails to parse.
QString parseWarningBlock()
{
    return QStringLiteral(
        "Hash parsing error in hashfile: 'hashes.txt' on line 2 (# comment): Token length "
        "exception near '# comment' (32 required but only 9 entered)\n"
        "\n"
        "* Token length exception: 1/2 hashes\n"
        "  This error happens if the wrong hash type is specified, if the hashes are\n"
        "  malformed, or if input is otherwise not as expected (for example, if the\n"
        "  --username or --dynamic-x option is used but no username or dynamic-tag is "
        "present)\n"
        "\n");
}

} // namespace

class TestPotfileCheck : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void okResultAddsShowAndLeft();
    void binaryHashFileShowIsAnOkResult();
    void noHashesLoadedIsMapped();
    void unknownFailureReportsTheCombinedStreams();
    void diagnosticIsCappedAndRedacted();
    void aCutSecretIsStillRedacted();
    void emptyOutputWithExit255IsMapped();
    void identifyTableBecomesChooseAHashType();
    void leftFailureKeepsTheShowCount();
    void binaryLeftOutputIsNotCountedAsText();
    void leftJsonObjectsNeedNoNewline();
    void showTimeoutIsAFailure();
    void truncatedOutputIsNotCounted();
    void leftTimeoutKeepsTheShowCount();
    void aSlowShowStillGivesLeftTheFullTimeout();
    void nonJsonShowOutputIsAFailure();
    void emptyShowOutputIsAnEmptyAnswer();
    void diagnosticsOnlyShowOutputIsAnEmptyAnswer();
    void parseWarningBlockOnShowIsAnEmptyAnswer();
    void parseWarningBlockOnLeftIsCounted();
    void malformedShowLinesAreReported();
    void malformedLeftJsonIsUnknown();
    void emptyLeftOutputCountsZero();
    void autoDetectIsRefusedBeforeAnyQuery();
    void fifoPotfileIsRejectedBeforeQuery();
    void cancelStopsTheQuery();
    void destructionCancelsTheToken();
    void startingAgainCancelsThePreviousToken();
    void anEmptyInputStartsNoQuery();
};

void TestPotfileCheck::initTestCase()
{
    qRegisterMetaType<PotfileCheckResult>("PotfileCheckResult");
}

void TestPotfileCheck::okResultAddsShowAndLeft()
{
    QList<QStringList> args;
    QList<int> timeouts;
    PotfileCheck check(
        nullptr, queryFrom(normalResult(showLine()), normalResult(leftLine()), &args, &timeouts));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, 1);
    QCOMPARE(result.totalCount, 1);
    QCOMPARE(result.entries.size(), 1);
    QVERIFY(!check.isRunning());

    QCOMPARE(args.size(), 2);
    QVERIFY(args.at(0).contains(QStringLiteral("--show")));
    QVERIFY(args.at(0).contains(QStringLiteral("--json")));
    QVERIFY(args.at(1).contains(QStringLiteral("--left")));
    QVERIFY(args.at(1).contains(QStringLiteral("--json")));
    QCOMPARE(timeouts.at(0), AppConstants::Hashcat::ShowTimeoutMs);
    QCOMPARE(timeouts.at(1), AppConstants::Hashcat::LeftTimeoutMs);
}

void TestPotfileCheck::binaryHashFileShowIsAnOkResult()
{
    PotfileCheck check(nullptr, queryFrom(normalResult(binaryHashFileShowLine()),
                                          normalResult(leftLine(QByteArrayLiteral("a")))));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.entries.size(), 1);
    QCOMPARE(result.entries.at(0).hash, QStringLiteral("hashes.hc22000"));
    QVERIFY(result.entries.at(0).hashIsFile);
}

void TestPotfileCheck::noHashesLoadedIsMapped()
{
    QList<QStringList> args;
    const HashcatResult failed =
        failedResult(244, QStringLiteral("Hash parsing error in hashfile: x"),
                     QStringLiteral("No hashes loaded."));
    PotfileCheck check(nullptr, queryFrom(failed, normalResult(), &args));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("could not load any hashes")));
    QCOMPARE(args.size(), 1);
}

void TestPotfileCheck::unknownFailureReportsTheCombinedStreams()
{
    const HashcatResult failed =
        failedResult(244, QStringLiteral("Hash parsing error in hashfile: x"),
                     QStringLiteral("something unexpected"));
    PotfileCheck check(nullptr, queryFrom(failed, normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("Hash parsing error")));
    QVERIFY(result.diagnostic.contains(QStringLiteral("something unexpected")));
}

void TestPotfileCheck::diagnosticIsCappedAndRedacted()
{
    const QString passwordSecret = QStringLiteral("736563726574");
    const QString usernameSecret = QStringLiteral("616c696365");
    QString showOutput = QStringLiteral("{\"password_hex\": \"%1\", \"username_hex\": \"%2\"}\n")
                             .arg(passwordSecret, usernameSecret);
    showOutput += QString(20000, QLatin1Char('x'));
    const HashcatResult failed = failedResult(1, showOutput, QStringLiteral("stderr detail"));

    PotfileCheck check(nullptr, queryFrom(failed, normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("stderr detail")));
    QVERIFY(result.diagnostic.contains(QStringLiteral("<redacted>")));
    QVERIFY(!result.diagnostic.contains(passwordSecret));
    QVERIFY(!result.diagnostic.contains(usernameSecret));
    QVERIFY(result.diagnostic.size() <= AppConstants::Hashcat::PotfileDiagnosticLimitChars + 1);
}

// A value the byte cap cuts in half has no closing quote; it must be
// redacted to the cut anyway.
void TestPotfileCheck::aCutSecretIsStillRedacted()
{
    const QString secret = QStringLiteral("0123456789abcdef0123456789abcdef");
    const int limit = AppConstants::Hashcat::PotfileDiagnosticLimitChars;
    // The record starts 20 characters before the cap, so the cap lands in the
    // middle of password_hex (the field prefix is 18 characters).
    const QString output = QString(limit - 20 - 18, QLatin1Char('x'))
                           + QStringLiteral("{\"password_hex\": \"") + secret
                           + QStringLiteral("\"}");
    const HashcatResult failed = failedResult(1, output, QString());

    PotfileCheck check(nullptr, queryFrom(failed, normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);
    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("<redacted>")));
    QVERIFY(!result.diagnostic.contains(secret));
    QVERIFY(!result.diagnostic.contains(secret.left(10)));
}

void TestPotfileCheck::emptyOutputWithExit255IsMapped()
{
    PotfileCheck check(nullptr, queryFrom(failedResult(255, QString(), QString()), normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("could not parse the input")));
}

void TestPotfileCheck::identifyTableBecomesChooseAHashType()
{
    const HashcatResult failed =
        failedResult(254,
                     QStringLiteral("The following 2 hash-modes match the structure of your "
                                    "input hash:\n"),
                     QStringLiteral("Please specify the hash-mode with -m [hash-mode]."));
    PotfileCheck check(nullptr, queryFrom(failed, normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("Choose a hash type")));
}

void TestPotfileCheck::leftFailureKeepsTheShowCount()
{
    const HashcatResult failed = failedResult(1, QString(), QStringLiteral("left exploded"));
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), failed));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::LeftUnknown);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, -1);
}

void TestPotfileCheck::binaryLeftOutputIsNotCountedAsText()
{
    QString binary = QStringLiteral("HCPX");
    binary.append(QChar(0));
    binary.append(QChar(1));

    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), normalResult(binary)));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::LeftUnknown);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, -1);
}

void TestPotfileCheck::leftJsonObjectsNeedNoNewline()
{
    // Binary hash files make hashcat concatenate JSON objects without EOLs.
    const QString left = leftLine(QByteArrayLiteral("a")) + leftLine(QByteArrayLiteral("b"));

    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), normalResult(left)));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, 2);
}

void TestPotfileCheck::showTimeoutIsAFailure()
{
    const HashcatResult timeout = timedOutResult(QStringLiteral("hashcat timed out"));
    PotfileCheck check(nullptr, queryFrom(timeout, normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("timed out")));
}

void TestPotfileCheck::truncatedOutputIsNotCounted()
{
    {
        PotfileCheck check(nullptr, queryFrom(truncatedResult(), normalResult()));
        QSignalSpy spy(&check, &PotfileCheck::finished);
        check.start(QStringLiteral("hashcat"), input());
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

        const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
        QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
        QVERIFY(result.diagnostic.contains(QStringLiteral("more output")));
    }
    {
        PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), truncatedResult()));
        QSignalSpy spy(&check, &PotfileCheck::finished);
        check.start(QStringLiteral("hashcat"), input());
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

        const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
        QCOMPARE(result.status, PotfileCheckResult::Status::LeftUnknown);
        QCOMPARE(result.left, -1);
        QVERIFY(result.diagnostic.contains(QStringLiteral("more output")));
    }
}

void TestPotfileCheck::leftTimeoutKeepsTheShowCount()
{
    const HashcatResult timeout = timedOutResult(QStringLiteral("hashcat timed out"));
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), timeout));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::LeftUnknown);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, -1);
}

void TestPotfileCheck::aSlowShowStillGivesLeftTheFullTimeout()
{
    QList<int> timeouts;
    auto query = [&timeouts](const QString &, const QStringList &used, int timeout,
                             const HashcatRunner::CancelToken &) {
        timeouts.append(timeout);
        const bool isLeft = used.contains(QStringLiteral("--left"));
        return QtConcurrent::run([isLeft] {
            if (!isLeft) {
                QThread::msleep(200);
            }
            return isLeft ? normalResult(leftLine()) : normalResult(showLine());
        });
    };
    PotfileCheck check(nullptr, query);
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    QCOMPARE(timeouts.size(), 2);
    QCOMPARE(timeouts.at(1), AppConstants::Hashcat::LeftTimeoutMs);
}

void TestPotfileCheck::nonJsonShowOutputIsAFailure()
{
    QList<QStringList> args;
    PotfileCheck check(nullptr,
                       queryFrom(normalResult(QStringLiteral("not-json")), normalResult(), &args));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QCOMPARE(args.size(), 1);
}

void TestPotfileCheck::emptyShowOutputIsAnEmptyAnswer()
{
    PotfileCheck check(nullptr,
                       queryFrom(normalResult(), normalResult(leftLine(QByteArrayLiteral("a"))
                                                              + leftLine(QByteArrayLiteral("b")))));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 0);
    QCOMPARE(result.left, 2);
}

// A reply that carries only a known diagnostic block is an empty answer:
// hashcat had nothing in the potfile for these hashes, and `--left` still
// has to run. Leading non-JSON lines are diagnostics; only noise after the
// payload makes the query fail.
void TestPotfileCheck::diagnosticsOnlyShowOutputIsAnEmptyAnswer()
{
    const QString show =
        QStringLiteral("Old potfile detected: /home/user/.local/share/hashcat/hashcat.pot\n"
                       "New potfile is: /home/user/.local/share/hashcat/hashcat.potfile \n\n");
    PotfileCheck check(
        nullptr, queryFrom(normalResult(show), normalResult(leftLine(QByteArrayLiteral("a"))
                                                            + leftLine(QByteArrayLiteral("b")))));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 0);
    QCOMPARE(result.left, 2);
    QCOMPARE(result.malformedCount, 0);
}

// hashcat 8.1.0 warns about unparsable input lines before an empty or partial
// --json payload; the warnings are not result lines.
void TestPotfileCheck::parseWarningBlockOnShowIsAnEmptyAnswer()
{
    PotfileCheck check(nullptr, queryFrom(normalResult(parseWarningBlock()),
                                          normalResult(leftLine(QByteArrayLiteral("a"))
                                                       + leftLine(QByteArrayLiteral("b")))));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 0);
    QCOMPARE(result.left, 2);
    QCOMPARE(result.malformedCount, 0);
}

void TestPotfileCheck::parseWarningBlockOnLeftIsCounted()
{
    const QString left = parseWarningBlock() + leftLine(QByteArrayLiteral("a"));
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), normalResult(left)));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, 1);
}

void TestPotfileCheck::malformedShowLinesAreReported()
{
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine() + QStringLiteral("\nnot json\n")),
                                          normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.malformedCount, 1);
}

void TestPotfileCheck::malformedLeftJsonIsUnknown()
{
    const QString left = leftLine() + QStringLiteral("\nnot a JSON object\n");
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), normalResult(left)));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::LeftUnknown);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, -1);
}

void TestPotfileCheck::emptyLeftOutputCountsZero()
{
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), normalResult()));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Ok);
    QCOMPARE(result.cracked, 1);
    QCOMPARE(result.left, 0);
}

void TestPotfileCheck::autoDetectIsRefusedBeforeAnyQuery()
{
    QList<QStringList> args;
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), normalResult(), &args));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    PotfileQueryInput autodetect = input();
    autodetect.parse.hashType = AppConstants::Hashcat::AutoDetectHashType;
    check.start(QStringLiteral("hashcat"), autodetect);
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 2000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("Choose a hash type")));
    QVERIFY(args.isEmpty());
}

void TestPotfileCheck::cancelStopsTheQuery()
{
    HashcatRunner::CancelToken token;
    PotfileCheck check(nullptr, cannedQuery(normalResult(), nullptr, &token, 1000));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_VERIFY_WITH_TIMEOUT(token != nullptr, 2000);
    check.cancel();
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::Canceled);
}

void TestPotfileCheck::destructionCancelsTheToken()
{
    HashcatRunner::CancelToken token;
    auto check =
        std::make_unique<PotfileCheck>(nullptr, cannedQuery(normalResult(), nullptr, &token, 500));

    check->start(QStringLiteral("hashcat"), input());
    QTRY_VERIFY_WITH_TIMEOUT(token != nullptr, 2000);
    check.reset();

    QVERIFY(token->load());
}

void TestPotfileCheck::startingAgainCancelsThePreviousToken()
{
    QList<HashcatRunner::CancelToken> tokens;
    auto query = [&tokens](const QString &, const QStringList &, int,
                           const HashcatRunner::CancelToken &token) {
        tokens.append(token);
        return QtConcurrent::run([] {
            QThread::msleep(300);
            return HashcatResult{};
        });
    };

    PotfileCheck check(nullptr, query);
    QSignalSpy spy(&check, &PotfileCheck::finished);

    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(tokens.size(), 1, 2000);
    check.start(QStringLiteral("hashcat"), input());
    QTRY_COMPARE_WITH_TIMEOUT(tokens.size(), 2, 2000);

    QVERIFY(tokens.at(0)->load());
    QVERIFY(!tokens.at(1)->load());
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);
}

void TestPotfileCheck::anEmptyInputStartsNoQuery()
{
    QList<QStringList> args;
    PotfileCheck check(nullptr, queryFrom(normalResult(showLine()), normalResult(), &args));
    QSignalSpy spy(&check, &PotfileCheck::finished);

    PotfileQueryInput empty;
    empty.hashInput = QStringLiteral("   ");
    check.start(QStringLiteral("hashcat"), empty);
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 2000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("Enter a hash")));
    QVERIFY(args.isEmpty());
}

void TestPotfileCheck::fifoPotfileIsRejectedBeforeQuery()
{
#ifdef Q_OS_WIN
    QSKIP("FIFOs are not available on this platform");
#else
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("fifo.potfile"));
    QCOMPARE(::mkfifo(QFile::encodeName(path).constData(), 0600), 0);

    int calls = 0;
    PotfileCheck check(nullptr, [&calls](const QString &, const QStringList &, int,
                                         const HashcatRunner::CancelToken &) {
        ++calls;
        return QtConcurrent::run([] { return HashcatResult{}; });
    });
    QSignalSpy spy(&check, &PotfileCheck::finished);

    PotfileQueryInput value = input();
    value.potfilePath = path;
    check.start(QStringLiteral("hashcat"), value);
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);

    const PotfileCheckResult result = spy.at(0).at(0).value<PotfileCheckResult>();
    QCOMPARE(calls, 0);
    QCOMPARE(result.status, PotfileCheckResult::Status::ShowFailed);
    QVERIFY(result.diagnostic.contains(QStringLiteral("regular file")));
#endif
}

int main(int argc, char *argv[])
{
    TestPotfileCheck test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_potfilecheck.moc"
