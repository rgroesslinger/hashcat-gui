/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "examples.h"
#include "examplesession.h"
#include "hashcatinfoparser.h"
#include "hashcatrunner.h"
#include "testenvironment.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStringList>

#include <algorithm>

namespace
{
bool outputContainsPassword(const QString &output, const QString &password)
{
    return std::ranges::any_of(output.split(QLatin1Char('\n')), [&password](const QString &line) {
        const QString trimmed = line.trimmed();
        return trimmed.size() > password.size() && trimmed.endsWith(password)
               && trimmed.at(trimmed.size() - password.size() - 1) == QLatin1Char(':');
    });
}
} // namespace

// The opt-in check against a real hashcat: the bundled examples and the two
// machine-readable queries the application parses. Run with
// HASHCAT_GUI_REAL_HASHCAT=/path/to/hashcat.
class TestRealHashcat : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void examplesCrack();
    void identifyMatchesTheParser();
    void exampleHashesMatchTheParser();

private:
    QString m_hashcat;
};

void TestRealHashcat::initTestCase()
{
    m_hashcat = qEnvironmentVariable("HASHCAT_GUI_REAL_HASHCAT");
    if (m_hashcat.isEmpty()) {
        QSKIP("set HASHCAT_GUI_REAL_HASHCAT to run the real-hashcat suite");
    }
    QVERIFY2(QFileInfo(m_hashcat).isFile() && QFileInfo(m_hashcat).isExecutable(),
             qPrintable(QStringLiteral("not an executable: %1").arg(m_hashcat)));
}

void TestRealHashcat::examplesCrack()
{
    QString directory;
    QString error;
    QVERIFY2(ExampleSession::materialize(&directory, &error), qPrintable(error));

    QFile goldenFile(QStringLiteral(QT_TESTCASE_SOURCEDIR "/tests/data/golden_argv.json"));
    QVERIFY2(goldenFile.open(QIODevice::ReadOnly), qPrintable(goldenFile.fileName()));
    const QJsonObject golden = QJsonDocument::fromJson(goldenFile.readAll()).object();
    goldenFile.close();

    for (const Examples::Entry &entry : Examples::All) {
        QString key = QFileInfo(QString(entry.resource)).completeBaseName();
        key.remove(QStringLiteral("example_"));
        QVERIFY2(golden.contains(key), qPrintable(QStringLiteral("no argv for %1").arg(key)));

        QStringList arguments;
        const QJsonArray values = golden.value(key).toArray();
        for (const auto &value : values) {
            QString argument = value.toString();
            argument.replace(QString(Examples::DataPrefix), directory);
            arguments << argument;
        }

        const HashcatResult result = HashcatRunner::execute(m_hashcat, arguments, 300000).result();
        const QString output = result.standardOutput + QLatin1Char('\n') + result.standardError;
        QVERIFY2(!result.timedOut,
                 qPrintable(QStringLiteral("%1 timed out").arg(QString(entry.resource))));
        QVERIFY2(result.exitStatus == QProcess::NormalExit && result.exitCode == 0,
                 qPrintable(QStringLiteral("%1 failed:\n%2").arg(QString(entry.resource), output)));
        QVERIFY2(outputContainsPassword(output, QString(entry.password)),
                 qPrintable(QStringLiteral("%1 did not produce %2:\n%3")
                                .arg(QString(entry.resource), QString(entry.password), output)));
    }
}

void TestRealHashcat::identifyMatchesTheParser()
{
    const HashcatResult result =
        HashcatRunner::execute(m_hashcat,
                               {QString(AppConstants::Hashcat::Identify),
                                QString(AppConstants::Hashcat::LogfileDisable),
                                QStringLiteral("73c9dcf774c02c8be878625d172b54bc")},
                               20000)
            .result();
    QVERIFY(!result.timedOut);
    const QString reply = result.standardOutput + QLatin1Char('\n') + result.standardError;
    const HashcatInfoParser::IdentifyResult parsed = HashcatInfoParser::parseIdentify(reply);
    QVERIFY2(parsed.status == HashcatInfoParser::IdentifyResult::Status::Matched,
             qPrintable(reply));
    const bool hasMd5 =
        std::ranges::any_of(parsed.matches, [](const HashcatInfoParser::IdentifiedHashMode &mode) {
            return mode.id == 0;
        });
    QVERIFY(hasMd5);
}

void TestRealHashcat::exampleHashesMatchTheParser()
{
    const HashcatResult result =
        HashcatRunner::execute(m_hashcat,
                               {QString(AppConstants::Hashcat::ExampleHashes),
                                QString(AppConstants::Hashcat::MachineReadable),
                                QString(AppConstants::Hashcat::LogfileDisable)},
                               60000)
            .result();
    QVERIFY(!result.timedOut);
    QVERIFY(!result.truncated);

    QMap<quint32, QString> hashModes;
    QString error;
    QVERIFY2(HashcatInfoParser::parseExampleHashes(result.standardOutput, hashModes, &error),
             qPrintable(error));
    QCOMPARE(hashModes.value(0), QStringLiteral("0 | MD5"));
    QVERIFY(hashModes.contains(1000));
}

int main(int argc, char *argv[])
{
    TestRealHashcat test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_realhashcat.moc"
