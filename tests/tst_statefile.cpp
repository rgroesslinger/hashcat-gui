/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "statefile.h"
#include "testenvironment.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

// The envelope of the files the application writes: the session it keeps
// between two runs and the settings the user exports share it, so the class
// that owns it has to write it, read it and refuse a file it cannot use.
class TestStateFile : public QObject
{
    Q_OBJECT

private slots:
    void aSectionSurvivesTheRoundTrip();
    void theWrittenFileHasTheExpectedShape();
    void writingASectionReplacesTheFile();
    void theValuesAreWrittenAsUtf8();
    void anotherSectionIsRefused();
    void aFileWithTwoSectionsReportsTheOther();
    void aFileWithoutSectionsIsRefused();
    void aSectionWithoutValuesIsRefused();
    void aCorruptFileIsRefused();
    void aJsonArrayIsRefused();
    void aMissingFileIsRefused();
    void aNegativeVersionIsRefused();
    void aStringVersionIsRefused();
    void aStringVersionIsRefusedWithoutThePresenceFlag();
    void anOversizedFileIsRefused();
    void aWriteThatFailsIsReported();
    void theErrorIsClearedOnSuccess();
    void nameListFormatsTheNames();
    void nameListCountsTheNamesItLeavesOut();
    void theUnknownValuesNoteNamesTheValues();
};

namespace
{
// A file in the scratch directory of the test.
QString scratchFile(const QString &name)
{
    return TestEnvironment::scratchDir().filePath(name);
}
} // namespace

using TestEnvironment::writeFile;

// What goes in comes out again: the values of a section, and the version
// they were written with.
void TestStateFile::aSectionSurvivesTheRoundTrip()
{
    const QString path = scratchFile(QStringLiteral("roundtrip.json"));

    QJsonObject values;
    values.insert(QStringLiteral("lineEdit_hashfile"), QStringLiteral("/tmp/hashes.txt"));
    values.insert(QStringLiteral("checkBox_outfile"), true);

    QString errorMessage;
    QVERIFY2(StateFile::write(path, AppConstants::FileSections::Session, 1, values, &errorMessage),
             qPrintable(errorMessage));
    QVERIFY(errorMessage.isEmpty());

    QJsonObject read;
    int version = 0;
    QStringList otherSections;
    QVERIFY2(StateFile::read(path, AppConstants::FileSections::Session, &read, &version,
                             &otherSections, &errorMessage),
             qPrintable(errorMessage));
    QCOMPARE(read, values);
    QCOMPARE(version, 1);
    QVERIFY(otherSections.isEmpty());
}

// The shape of the file is what the other programs and the tests read, so it
// is pinned here.
void TestStateFile::theWrittenFileHasTheExpectedShape()
{
    const QString path = scratchFile(QStringLiteral("shape.json"));

    QJsonObject values;
    values.insert(QStringLiteral("lineEdit_hashfile"), QStringLiteral("/tmp/hashes.txt"));

    QVERIFY(StateFile::write(path, AppConstants::FileSections::Session, 1, values, nullptr));

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    file.close();

    // The envelope holds the sections and nothing else.
    QCOMPARE(root.keys(), QStringList{QStringLiteral("sections")});

    const QJsonObject sections = root.value(QStringLiteral("sections")).toObject();
    QCOMPARE(sections.keys(), QStringList{QString(AppConstants::FileSections::Session)});

    const QJsonObject section =
        sections.value(QString(AppConstants::FileSections::Session)).toObject();
    QCOMPARE(section.value(QStringLiteral("version")).toInt(), 1);
    QCOMPARE(section.value(QStringLiteral("values")).toObject(), values);
}

// Writing a section replaces the whole file: a section an earlier write put
// there does not survive next to it. The caller decides what the file holds;
// a combined file would be written in one call, not merged in.
void TestStateFile::writingASectionReplacesTheFile()
{
    const QString path = scratchFile(QStringLiteral("replace.json"));

    QJsonObject session;
    session.insert(QStringLiteral("lineEdit_hashfile"), QStringLiteral("/tmp/hashes.txt"));
    QVERIFY(StateFile::write(path, AppConstants::FileSections::Session, 1, session, nullptr));

    QJsonObject settings;
    settings.insert(QStringLiteral("hashcatPath"), QStringLiteral("/opt/hashcat"));
    QVERIFY(StateFile::write(path, AppConstants::FileSections::Settings, 1, settings, nullptr));

    QJsonObject values;
    int version = 0;
    QStringList otherSections;
    QString errorMessage;
    QVERIFY2(StateFile::read(path, AppConstants::FileSections::Settings, &values, &version,
                             &otherSections, &errorMessage),
             qPrintable(errorMessage));
    QCOMPARE(values, settings);
    QVERIFY(otherSections.isEmpty());

    // The session of the first write is gone, not kept beside the settings.
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, &values, &version,
                             &otherSections, &errorMessage));
    QCOMPARE(otherSections, QStringList{QString(AppConstants::FileSections::Settings)});
}

// The values are written as UTF-8, so the bytes on disk are the encoded
// characters and a reader that is not this program sees the same text.
void TestStateFile::theValuesAreWrittenAsUtf8()
{
    const QString path = scratchFile(QStringLiteral("utf8.json"));
    const QString text = QStringLiteral("W\u00f6rterbuch \u2013 \u00e4\u00f6\u00fc\u00df");

    QJsonObject values;
    values.insert(QStringLiteral("lineEdit_hashfile"), text);
    QVERIFY(StateFile::write(path, AppConstants::FileSections::Session, 1, values, nullptr));

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray bytes = file.readAll();
    file.close();
    QVERIFY(bytes.contains(text.toUtf8()));
}

// A file that holds something else is not a file of this kind. The message
// says what it does hold, so the user knows what they picked.
void TestStateFile::anotherSectionIsRefused()
{
    const QString path = scratchFile(QStringLiteral("settings_only.json"));

    QJsonObject values;
    values.insert(QStringLiteral("hashcatPath"), QStringLiteral("/usr/bin/hashcat"));
    QVERIFY(StateFile::write(path, AppConstants::FileSections::Settings, 1, values, nullptr));

    QString errorMessage;
    QJsonObject read;
    int version = 0;
    QStringList otherSections;
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, &read, &version,
                             &otherSections, &errorMessage));
    QVERIFY(errorMessage.contains(QString(AppConstants::FileSections::Session)));
    QVERIFY(errorMessage.contains(QString(AppConstants::FileSections::Settings)));
    QCOMPARE(otherSections, QStringList{QString(AppConstants::FileSections::Settings)});
    QVERIFY(read.isEmpty());
}

// A file that holds both is read for the section that is wanted; the other
// one is reported, so that the user knows it was not applied.
void TestStateFile::aFileWithTwoSectionsReportsTheOther()
{
    const QString path = scratchFile(QStringLiteral("both.json"));

    QJsonObject session;
    session.insert(QStringLiteral("version"), 1);
    session.insert(QStringLiteral("values"), QJsonObject{{QStringLiteral("lineEdit_hashfile"),
                                                          QStringLiteral("/tmp/hashes.txt")}});
    QJsonObject settings;
    settings.insert(QStringLiteral("version"), 1);
    settings.insert(QStringLiteral("values"), QJsonObject{{QStringLiteral("hashcatPath"),
                                                           QStringLiteral("/usr/bin/hashcat")}});

    QJsonObject root;
    root.insert(QStringLiteral("sections"),
                QJsonObject{{QString(AppConstants::FileSections::Session), session},
                            {QString(AppConstants::FileSections::Settings), settings}});
    QVERIFY(writeFile(path, QJsonDocument(root).toJson()));

    QString errorMessage;
    QJsonObject read;
    int version = 0;
    QStringList otherSections;
    QVERIFY(StateFile::read(path, AppConstants::FileSections::Session, &read, &version,
                            &otherSections, &errorMessage));
    QVERIFY(errorMessage.isEmpty());
    QCOMPARE(otherSections, QStringList{QString(AppConstants::FileSections::Settings)});
    QCOMPARE(read.value(QStringLiteral("lineEdit_hashfile")).toString(),
             QStringLiteral("/tmp/hashes.txt"));
}

// A file without sections is not one of ours.
void TestStateFile::aFileWithoutSectionsIsRefused()
{
    const QString path = scratchFile(QStringLiteral("no_sections.json"));
    QVERIFY(writeFile(path, R"({"version": 1, "MainWindow": {}})"));

    QString errorMessage;
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, nullptr, nullptr, nullptr,
                             &errorMessage));
    QVERIFY(!errorMessage.isEmpty());
}

// A section without values cannot be applied either.
void TestStateFile::aSectionWithoutValuesIsRefused()
{
    const QString path = scratchFile(QStringLiteral("no_values.json"));

    QJsonObject root;
    root.insert(QStringLiteral("sections"),
                QJsonObject{{QString(AppConstants::FileSections::Session),
                             QJsonObject{{QStringLiteral("version"), 1}}}});
    QVERIFY(writeFile(path, QJsonDocument(root).toJson()));

    QString errorMessage;
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, nullptr, nullptr, nullptr,
                             &errorMessage));
    QVERIFY(errorMessage.contains(QString(AppConstants::FileSections::Session)));
}

// A file that is not JSON at all.
void TestStateFile::aCorruptFileIsRefused()
{
    const QString path = scratchFile(QStringLiteral("corrupt.json"));
    QVERIFY(writeFile(path, "this is not json"));

    QString errorMessage;
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, nullptr, nullptr, nullptr,
                             &errorMessage));
    QVERIFY(!errorMessage.isEmpty());
}

// Valid JSON that is not an object: there is no parse error to report, so the
// message names what the file lacks instead of saying "no error occurred".
void TestStateFile::aJsonArrayIsRefused()
{
    const QString path = scratchFile(QStringLiteral("array.json"));
    QVERIFY(writeFile(path, "[1, 2, 3]"));

    QString errorMessage;
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, nullptr, nullptr, nullptr,
                             &errorMessage));
    QVERIFY2(errorMessage.contains(QStringLiteral("JSON object")), qPrintable(errorMessage));
}

// A file that is not there.
void TestStateFile::aMissingFileIsRefused()
{
    QString errorMessage;
    QVERIFY(!StateFile::read(scratchFile(QStringLiteral("missing.json")),
                             AppConstants::FileSections::Session, nullptr, nullptr, nullptr,
                             &errorMessage));
    QVERIFY(!errorMessage.isEmpty());
}

// An explicit negative version is malformed, not the "no version at all" hand
// edit that reads as -1; such a file must never be applied or overwritten.
void TestStateFile::aNegativeVersionIsRefused()
{
    const QString path = scratchFile(QStringLiteral("negative-version.json"));
    QVERIFY(writeFile(path, R"({"sections": {"session": {"version": -5, "values": {}}}})"));

    const StateFile::Document document = StateFile::readDocument(
        path, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
    QCOMPARE(document.status, StateFile::Status::Unreadable);
    QVERIFY(!document.error.isEmpty());
}

// A version has to be a number. A string was silently read as "no version",
// which applied a file of an unknown shape as if it were a hand-edited one.
void TestStateFile::aStringVersionIsRefused()
{
    const QString path = scratchFile(QStringLiteral("string-version.json"));
    QVERIFY(writeFile(path, R"({"sections": {"session": {"version": "99", "values": {}}}})"));

    const StateFile::Document document = StateFile::readDocument(
        path, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
    QCOMPARE(document.status, StateFile::Status::Unreadable);
    QVERIFY(!document.error.isEmpty());

    // A section without a version key is still the hand-edited form that is
    // applied like an older file.
    const QString unversioned = scratchFile(QStringLiteral("no-version.json"));
    QVERIFY(writeFile(unversioned, R"({"sections": {"session": {"values": {}}}})"));
    QCOMPARE(StateFile::readDocument(unversioned, AppConstants::FileSections::Session,
                                     AppConstants::Sessions::Version)
                 .status,
             StateFile::Status::Read);
}

void TestStateFile::aStringVersionIsRefusedWithoutThePresenceFlag()
{
    const QString path = scratchFile(QStringLiteral("string-version-direct.json"));
    QVERIFY(
        writeFile(path, R"({"sections": {"session": {"version": "99", "values": {"kept": 1}}}})"));

    QJsonObject values;
    values.insert(QStringLiteral("stale"), true);
    int version = 0;
    QString errorMessage;
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, &values, &version, nullptr,
                             &errorMessage));
    QVERIFY(values.isEmpty());
    QCOMPARE(version, -1);
    QVERIFY(errorMessage.contains(QStringLiteral("not a number")));
}

void TestStateFile::anOversizedFileIsRefused()
{
    const QString path = scratchFile(QStringLiteral("oversized.json"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write(QByteArray(AppConstants::Files::MaxStateFileBytes + 1, ' '))
            == AppConstants::Files::MaxStateFileBytes + 1);
    file.close();

    QString errorMessage;
    QVERIFY(!StateFile::read(path, AppConstants::FileSections::Session, nullptr, nullptr, nullptr,
                             &errorMessage));
    QVERIFY(errorMessage.contains(QStringLiteral("too large")));
}

// A write that cannot succeed is reported, and a nullptr errorMessage is the
// documented default and must be just as valid on the failing path.
void TestStateFile::aWriteThatFailsIsReported()
{
    QString errorMessage;
    QVERIFY(!StateFile::write(QStringLiteral("/this/path/does/not/exist/state.json"),
                              AppConstants::FileSections::Session, 1, QJsonObject(),
                              &errorMessage));
    QVERIFY(!errorMessage.isEmpty());

    QVERIFY(!StateFile::write(QStringLiteral("/this/path/does/not/exist/state.json"),
                              AppConstants::FileSections::Session, 1, QJsonObject(), nullptr));
}

// The error of an earlier failure must not show up as the error of a
// successful read.
void TestStateFile::theErrorIsClearedOnSuccess()
{
    const QString path = scratchFile(QStringLiteral("cleared.json"));
    QVERIFY(StateFile::write(path, AppConstants::FileSections::Session, 1, QJsonObject(), nullptr));

    QString errorMessage = QStringLiteral("left over from an earlier failure");
    QVERIFY(StateFile::read(path, AppConstants::FileSections::Session, nullptr, nullptr, nullptr,
                            &errorMessage));
    QVERIFY(errorMessage.isEmpty());
}

// The list of names is one sentence, whatever the number of names.
void TestStateFile::nameListFormatsTheNames()
{
    QVERIFY(StateFile::nameList({}).isEmpty());
    QCOMPARE(StateFile::nameList({QStringLiteral("a")}), QStringLiteral("a"));
    QCOMPARE(StateFile::nameList({QStringLiteral("a"), QStringLiteral("b")}),
             QStringLiteral("a and b"));
    QCOMPARE(StateFile::nameList({QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")}),
             QStringLiteral("a, b and c"));
}

void TestStateFile::nameListCountsTheNamesItLeavesOut()
{
    QStringList names;
    for (int i = 0; i < 13; ++i) {
        names << QStringLiteral("name%1").arg(i);
    }

    const QString list = StateFile::nameList(names, 10);
    QVERIFY(list.contains(QStringLiteral("name0")));
    QVERIFY(list.contains(QStringLiteral("name9")));
    QVERIFY(!list.contains(QStringLiteral("name10")));
    QVERIFY(list.contains(QStringLiteral("3 more")));

    // A zero or negative limit must not produce an empty list sentence.
    const QString clamped = StateFile::nameList(names, 0);
    QVERIFY(clamped.contains(QStringLiteral("name0")));
    QVERIFY(clamped.contains(QStringLiteral("12 more")));
}

// The note about the values a file names that this version does not know names
// them, in one sentence.
void TestStateFile::theUnknownValuesNoteNamesTheValues()
{
    QVERIFY(StateFile::unknownValuesNote({}).isEmpty());

    const QString note = StateFile::unknownValuesNote(
        {QStringLiteral("lineEdit_mask"), QStringLiteral("spinBox_runtime")});
    QVERIFY(note.contains(QStringLiteral("lineEdit_mask")));
    QVERIFY(note.contains(QStringLiteral("spinBox_runtime")));
}

int main(int argc, char *argv[])
{
    TestStateFile test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_statefile.moc"
