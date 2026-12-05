/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "potfilequery.h"
#include "testenvironment.h"

#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>

class TestPotfileQuery : public QObject
{
    Q_OBJECT

private slots:
    void showArgsHaveAStableOrder();
    void leftArgsRequestJsonWithoutAFormat();
    void emptyPotfilePathIsOmitted();
    void autoDetectOmitsTheHashType();
    void recipeAndHexSaltAreForwarded();
    void aLeadingDashIsProtected();
    void sessionsAreUnique();
    void resolveOnlyTreatsExistingPathsAsPaths();
    void relativePathsResolveAgainstTheProgramDirectory();
    void driveRelativePathIsNotJoinedOntoTheProgramDirectory();
    void defaultPotfileCandidatesCoverBothLayouts();
};

void TestPotfileQuery::showArgsHaveAStableOrder()
{
    PotfileQueryInput input;
    input.hashInput = QStringLiteral("5d41402abc4b2a76b9719d911017c592");
    input.parse.hashType = 0;
    input.potfilePath = QStringLiteral("/tmp/my.potfile");
    input.parse.username = true;

    const QStringList args = PotfileQuery::showArgs(input);
    int i = 0;
    QCOMPARE(args.at(i++), QStringLiteral("--show"));
    QCOMPARE(args.at(i++), QStringLiteral("--logfile-disable"));
    QCOMPARE(args.at(i++), QStringLiteral("--deprecated-check-disable"));
    QVERIFY(args.at(i++).startsWith(QStringLiteral("--session=hcgui-pot-")));
    QCOMPARE(args.at(i++), QStringLiteral("--json"));
    QCOMPARE(args.at(i++), QStringLiteral("-m"));
    QCOMPARE(args.at(i++), QStringLiteral("0"));
    QCOMPARE(args.at(i++), QStringLiteral("--potfile-path"));
    QCOMPARE(args.at(i++), QStringLiteral("/tmp/my.potfile"));
    QCOMPARE(args.at(i++), QStringLiteral("--username"));
    QCOMPARE(args.at(i++), input.hashInput);
    QCOMPARE(i, args.size());
}

void TestPotfileQuery::leftArgsRequestJsonWithoutAFormat()
{
    PotfileQueryInput input;
    input.hashInput = QStringLiteral("hash");
    input.parse.hashType = 1000;

    const QStringList args = PotfileQuery::leftArgs(input);
    QCOMPARE(args.first(), QStringLiteral("--left"));
    QVERIFY(args.contains(QStringLiteral("--logfile-disable")));
    QVERIFY(args.contains(QStringLiteral("--deprecated-check-disable")));
    QVERIFY(args.contains(QStringLiteral("--json")));
    QVERIFY(!args.contains(QStringLiteral("--outfile-format")));
    QCOMPARE(args.last(), QStringLiteral("hash"));
}

void TestPotfileQuery::emptyPotfilePathIsOmitted()
{
    PotfileQueryInput input;
    input.hashInput = QStringLiteral("hash");

    QVERIFY(!PotfileQuery::showArgs(input).contains(QStringLiteral("--potfile-path")));
    QVERIFY(!PotfileQuery::leftArgs(input).contains(QStringLiteral("--potfile-path")));
}

void TestPotfileQuery::autoDetectOmitsTheHashType()
{
    PotfileQueryInput input;
    input.hashInput = QStringLiteral("hash");
    input.parse.hashType = AppConstants::Hashcat::AutoDetectHashType;

    QVERIFY(!PotfileQuery::showArgs(input).contains(QStringLiteral("-m")));

    input.parse.hashType = -1;
    QVERIFY(!PotfileQuery::showArgs(input).contains(QStringLiteral("-m")));
}

// Mode 4000 needs its recipe for --show as well, and a hex salt changes how
// every query reads the input.
void TestPotfileQuery::recipeAndHexSaltAreForwarded()
{
    PotfileQueryInput input;
    input.hashInput = QStringLiteral("a-hash");
    input.parse.hashType = AppConstants::Hashcat::RecipeHashType;
    input.parse.hashRecipe = QStringLiteral("md5(md5(salt) . pass)");
    input.parse.hexSalt = true;

    const QStringList args = PotfileQuery::showArgs(input);
    const qsizetype type = args.indexOf(QStringLiteral("-m"));
    QCOMPARE(args.value(type + 1), QString::number(AppConstants::Hashcat::RecipeHashType));
    const qsizetype recipe = args.indexOf(QStringLiteral("--hash-recipe"));
    QVERIFY(recipe > type);
    QCOMPARE(args.value(recipe + 1), input.parse.hashRecipe);
    QVERIFY(args.contains(QStringLiteral("--hex-salt")));

    // A recipe for another type is stale and stays out, like the builder.
    input.parse.hashType = 0;
    QVERIFY(!PotfileQuery::showArgs(input).contains(QStringLiteral("--hash-recipe")));
}

void TestPotfileQuery::aLeadingDashIsProtected()
{
    PotfileQueryInput input;
    input.hashInput = QStringLiteral("-not-a-hash");

    const QStringList args = PotfileQuery::showArgs(input);
    QCOMPARE(args.at(args.size() - 2), QStringLiteral("--"));
    QCOMPARE(args.last(), input.hashInput);
}

void TestPotfileQuery::sessionsAreUnique()
{
    PotfileQueryInput input;
    input.hashInput = QStringLiteral("hash");

    const QStringList show = PotfileQuery::showArgs(input);
    QString first;
    for (const QString &arg : show) {
        if (arg.startsWith(QStringLiteral("--session="))) {
            first = arg;
            break;
        }
    }
    const QStringList left = PotfileQuery::leftArgs(input);
    QString second;
    for (const QString &arg : left) {
        if (arg.startsWith(QStringLiteral("--session="))) {
            second = arg;
            break;
        }
    }

    QVERIFY(!first.isEmpty());
    QVERIFY(!second.isEmpty());
    QVERIFY(first != second);
}

void TestPotfileQuery::resolveOnlyTreatsExistingPathsAsPaths()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("hashes.txt"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    QCOMPARE(PotfileQuery::resolveHashInput(path), QFileInfo(path).absoluteFilePath());
    QCOMPARE(PotfileQuery::resolveHashInput(QStringLiteral("missing-hashes.txt")),
             QStringLiteral("missing-hashes.txt"));
    QCOMPARE(PotfileQuery::resolveHashInput(QStringLiteral("$2b$12$abcdefghijklmnopqrstuv/xyz")),
             QStringLiteral("$2b$12$abcdefghijklmnopqrstuv/xyz"));
}

void TestPotfileQuery::relativePathsResolveAgainstTheProgramDirectory()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString program = dir.filePath(QStringLiteral("hashcat"));
    const QString hashFile = dir.filePath(QStringLiteral("hashes.txt"));
    QFile file(hashFile);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    QCOMPARE(PotfileQuery::resolvePath(QStringLiteral("hashcat.potfile"), program),
             QFileInfo(dir.filePath(QStringLiteral("hashcat.potfile"))).absoluteFilePath());
    QCOMPARE(PotfileQuery::resolveHashInput(QStringLiteral("hashes.txt"), program),
             QFileInfo(hashFile).absoluteFilePath());
    // An absolute path is never rebased.
    QCOMPARE(PotfileQuery::resolvePath(hashFile, program), hashFile);
}

void TestPotfileQuery::driveRelativePathIsNotJoinedOntoTheProgramDirectory()
{
#ifdef Q_OS_WIN
    const QString program = QStringLiteral("C:/Program Files/hashcat/hashcat.exe");
    const QString resolved = PotfileQuery::resolvePath(QStringLiteral("C:hashes.txt"), program);

    QVERIFY(QFileInfo(resolved).isAbsolute());
    QVERIFY(!resolved.contains(QStringLiteral("hashcat/C:")));
    QVERIFY(!resolved.contains(QStringLiteral("hashcat\\C:")));
#else
    QSKIP("Drive-relative paths are Windows-only.");
#endif
}

void TestPotfileQuery::defaultPotfileCandidatesCoverBothLayouts()
{
    QVERIFY(PotfileQuery::defaultPotfileCandidates(QString()).isEmpty());

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString program = dir.filePath(QStringLiteral("hashcat"));
    const QStringList candidates = PotfileQuery::defaultPotfileCandidates(program);
    const QString besideBinary =
        QFileInfo(dir.filePath(QStringLiteral("hashcat.potfile"))).absoluteFilePath();
    const QString profile =
        QFileInfo(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                  + QStringLiteral("/hashcat/hashcat.potfile"))
            .absoluteFilePath();
    QVERIFY(candidates.contains(besideBinary));
    QVERIFY(candidates.contains(profile));

    // The inspector pre-fills the first candidate that exists. A Windows
    // installed copy keeps its potfile in %LOCALAPPDATA%; elsewhere the
    // beside-binary file is the portable location.
#ifdef Q_OS_WIN
    QCOMPARE(candidates.first(), profile);
    QCOMPARE(candidates.at(1), besideBinary);
#else
    QCOMPARE(candidates.first(), besideBinary);
    QCOMPARE(candidates.at(1), profile);
#endif

    // Canonical and de-duplicated.
    QStringList deduped = candidates;
    deduped.removeDuplicates();
    QCOMPARE(candidates.size(), deduped.size());
}

int main(int argc, char *argv[])
{
    TestPotfileQuery test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_potfilequery.moc"
