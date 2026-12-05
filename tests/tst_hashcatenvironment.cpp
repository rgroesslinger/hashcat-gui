/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "hashcatenvironment.h"
#include "settingsmanager.h"
#include "testenvironment.h"

#include <QDir>
#include <QFileInfo>

class TestHashcatEnvironment : public QObject
{
    Q_OBJECT

private slots:
    void anEmptyPathResolvesNothing();
    void aResolvedProgramProvidesTheDerivedPaths();
    void reloadFollowsTheSettings();
};

void TestHashcatEnvironment::anEmptyPathResolvesNothing()
{
    const HashcatEnvironment environment;
    QVERIFY(environment.configuredPath().isEmpty());
    QVERIFY(environment.resolvedPath().isEmpty());
}

void TestHashcatEnvironment::aResolvedProgramProvidesTheDerivedPaths()
{
    const QString program =
        TestEnvironment::writeSearchableExecutable(QStringLiteral("hashcat-environment"));
    QVERIFY2(!program.isEmpty(), "the stand-in executable could not be written");

    const HashcatEnvironment environment(program);
    QCOMPARE(environment.configuredPath(), program);
    QCOMPARE(environment.resolvedPath(), QFileInfo(program).absoluteFilePath());
    QCOMPARE(environment.resolveDataPath(QStringLiteral("words.txt")),
             QDir(QFileInfo(program).absolutePath()).filePath(QStringLiteral("words.txt")));
    QVERIFY(!environment.defaultPotfileCandidates().isEmpty());
}

void TestHashcatEnvironment::reloadFollowsTheSettings()
{
    const QString program =
        TestEnvironment::writeSearchableExecutable(QStringLiteral("hashcat-environment-reload"));
    QVERIFY2(!program.isEmpty(), "the stand-in executable could not be written");

    HashcatEnvironment environment;
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, program);
    environment.reloadFromSettings();
    QCOMPARE(environment.resolvedPath(), QFileInfo(program).absoluteFilePath());
}

int main(int argc, char *argv[])
{
    TestHashcatEnvironment test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_hashcatenvironment.moc"
