/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "masklibrary.h"
#include "testenvironment.h"
#include "usermasklibrary.h"

#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QTest>

#include <algorithm>
#include <filesystem>
#include <system_error>

namespace
{
QString scratchFile(const QString &name)
{
    return TestEnvironment::scratchDir().filePath(name);
}

MaskLibrary::Template entry(const QString &name, const QString &mask,
                            std::array<QString, 8> charsets = {})
{
    MaskLibrary::Template result;
    result.category = MaskLibrary::TemplateCategory::User;
    result.title = name;
    result.mask = mask;
    result.charsets = std::move(charsets);
    return result;
}

QJsonArray eightCharsets(const QString &first = QString())
{
    QJsonArray charsets;
    charsets.append(first);
    for (int i = 1; i < 8; ++i) {
        charsets.append(QString());
    }
    return charsets;
}

QStringList entryNames(const QList<MaskLibrary::Template> &entries)
{
    QStringList names;
    for (const MaskLibrary::Template &entry : entries) {
        names << entry.title;
    }
    return names;
}

bool writeDocument(const QString &path, const QJsonObject &section)
{
    QJsonObject sections;
    sections.insert(QString(AppConstants::FileSections::MaskLibrary), section);
    QJsonObject root;
    root.insert(QStringLiteral("sections"), sections);
    return TestEnvironment::writeFile(path, QJsonDocument(root).toJson(QJsonDocument::Indented));
}

QByteArray fileContents(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}
} // namespace

// The user's mask library file: reading it back, refusing what it cannot use
// and validating one entry before it is written.
class TestUserMaskLibrary : public QObject
{
    Q_OBJECT

private slots:
    void aMissingFileIsAnEmptyWritableLibrary();
    void entriesSurviveTheRoundTrip();
    void saveCreatesTheParentDirectory();
    void backupPreservesTheFileAndUsesAFreeName();
    void aDirectoryIsUnreadable();
    void aNewerVersionIsRefused();
    void anOlderVersionAppliesWithANote();
    void aFileWithoutAnEntryListIsMalformed();
    void badEntriesAreSkippedIndividually();
    void duplicateNamesAreRenamedOnLoad();
    void charsetsArePaddedAndWrongTypesNoted();
    void outOfRangeBoundsAreClamped();
    void anInvertedIncrementRangeIsSkipped();
    void anIncrementPastTheMaskIsRefused();
    void validateExpandsEverySlot();
    void mergeImportsUnderUniqueNames();
    void percentReferencesInNamesStayLiteral();
    void storeEditsKeepNamesUnique();
    void storeImportReportsWhatItMerged();
    void storeImportOfAnEmptyLibraryWritesNothing();
    void saveValidatesEntriesAndMaskPaths();
    void unknownSectionKeysAreNotedAsLossy();
    void storeFailuresAllowNoErrorOutput();
    void storeNormalizesIncrementOffPresetsAndKeepsExamples();
    void missingCharsetFilesAreNotedOnLoad();
    void exportRejectsReadOnlyAndOwnPath();
    void readOnlyStoreRefusesImport();
};

void TestUserMaskLibrary::aMissingFileIsAnEmptyWritableLibrary()
{
    const UserMaskLibrary::LoadResult result =
        UserMaskLibrary::load(scratchFile(QStringLiteral("does-not-exist.json")), QString());
    QCOMPARE(result.status, StateFile::Status::Read);
    QVERIFY(result.entries.isEmpty());
    QVERIFY(result.notes.isEmpty());
    QVERIFY(result.error.isEmpty());
    QVERIFY(!result.lossy);
}

void TestUserMaskLibrary::entriesSurviveTheRoundTrip()
{
    const QString path = scratchFile(QStringLiteral("roundtrip-library.json"));

    MaskLibrary::Template umlauts = entry(QStringLiteral("Umlauts"), QStringLiteral("?1?d"));
    umlauts.charsets.at(0) = QStringLiteral("äöüß");
    umlauts.description = QStringLiteral("Lowercase umlauts followed by a digit.");

    MaskLibrary::Template growing = entry(QStringLiteral("Growing"), QStringLiteral("?d?d?d?d"));
    growing.increment = true;
    growing.incrementMin = 2;
    growing.incrementMax = 4;
    growing.incrementInverse = true;

    QString error;
    QVERIFY2(UserMaskLibrary::save(path, {umlauts, growing}, &error), qPrintable(error));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.status, StateFile::Status::Read);
    QVERIFY(result.error.isEmpty());
    QVERIFY(!result.lossy);
    QCOMPARE(result.entries.size(), 2);

    const MaskLibrary::Template &first = result.entries.at(0);
    QCOMPARE(first.title, umlauts.title);
    // Loaded entries are all "My templates".
    QCOMPARE(first.category, MaskLibrary::TemplateCategory::User);
    QCOMPARE(first.description, umlauts.description);
    QCOMPARE(first.mask, umlauts.mask);
    QCOMPARE(first.charsets, umlauts.charsets);
    QVERIFY(first.example.isEmpty());

    const MaskLibrary::Template &second = result.entries.at(1);
    QVERIFY(second.description.isEmpty());
    QVERIFY(second.increment);
    QCOMPARE(second.incrementMin, 2);
    QCOMPARE(second.incrementMax, 4);
    QVERIFY(second.incrementInverse);
    QVERIFY(second.example.isEmpty());
}

void TestUserMaskLibrary::saveCreatesTheParentDirectory()
{
    const QString path = scratchFile(QStringLiteral("nested/dir/library.json"));
    QDir().rmdir(scratchFile(QStringLiteral("nested/dir")));

    QString error;
    QVERIFY2(
        UserMaskLibrary::save(path, {entry(QStringLiteral("One"), QStringLiteral("?d"))}, &error),
        qPrintable(error));
    QVERIFY(QFile::exists(path));
}

void TestUserMaskLibrary::backupPreservesTheFileAndUsesAFreeName()
{
    const QString path = scratchFile(QStringLiteral("backup-library.json"));
    const QByteArray original = QByteArrayLiteral("{ \"original\": true }\n");
    QVERIFY(TestEnvironment::writeFile(path, original));

    QString backup;
    QString error;
    QVERIFY2(UserMaskLibrary::backup(path, &backup, &error), qPrintable(error));
    QCOMPARE(backup, path + QStringLiteral(".bak"));
    QVERIFY(QFile::exists(path));
    QCOMPARE(fileContents(backup), original);

    // A second backup never overwrites the first.
    QString secondBackup;
    QVERIFY2(UserMaskLibrary::backup(path, &secondBackup, &error), qPrintable(error));
    QCOMPARE(secondBackup, path + QStringLiteral(".bak.1"));
    QCOMPARE(fileContents(secondBackup), original);

    // Nothing to preserve when the file is absent.
    QString missingBackup = QStringLiteral("unchanged");
    QVERIFY2(UserMaskLibrary::backup(scratchFile(QStringLiteral("missing-backup.json")),
                                     &missingBackup, &error),
             qPrintable(error));
    QVERIFY(missingBackup.isEmpty());
}

void TestUserMaskLibrary::aDirectoryIsUnreadable()
{
    const QString path = scratchFile(QStringLiteral("library-directory"));
    QDir().mkpath(path);

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.status, StateFile::Status::Unreadable);
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.entries.isEmpty());
}

void TestUserMaskLibrary::aNewerVersionIsRefused()
{
    const QString path = scratchFile(QStringLiteral("newer-library.json"));
    QJsonObject values;
    values.insert(QStringLiteral("entries"),
                  QJsonArray{QJsonObject{{QStringLiteral("name"), QStringLiteral("Future")}}});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version + 1);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.status, StateFile::Status::Newer);
    // The values carried by a newer document are ignored.
    QVERIFY(result.entries.isEmpty());
    QVERIFY(result.error.contains(QString::number(AppConstants::MaskLibrary::Version + 1)));
}

void TestUserMaskLibrary::anOlderVersionAppliesWithANote()
{
    const QString path = scratchFile(QStringLiteral("older-library.json"));
    QJsonObject entryObject;
    entryObject.insert(QStringLiteral("name"), QStringLiteral("Old"));
    entryObject.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{entryObject});
    QJsonObject section;
    section.insert(QStringLiteral("version"), 0);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.status, StateFile::Status::Older);
    QCOMPARE(entryNames(result.entries), QStringList{QStringLiteral("Old")});
    QVERIFY(!result.notes.isEmpty());
    QVERIFY(result.notes.first().contains(QStringLiteral("older version")));
    QVERIFY(result.lossy);
}

void TestUserMaskLibrary::aFileWithoutAnEntryListIsMalformed()
{
    const QString path = scratchFile(QStringLiteral("no-entries.json"));
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), QJsonObject{});
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.status, StateFile::Status::Unreadable);
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.entries.isEmpty());
}

void TestUserMaskLibrary::badEntriesAreSkippedIndividually()
{
    const QString path = scratchFile(QStringLiteral("bad-entries.json"));
    QJsonObject first;
    first.insert(QStringLiteral("id"), QStringLiteral("same"));
    first.insert(QStringLiteral("name"), QStringLiteral("First"));
    first.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    first.insert(QStringLiteral("charsets"), eightCharsets());
    QJsonObject duplicate;
    duplicate.insert(QStringLiteral("id"), QStringLiteral("same"));
    duplicate.insert(QStringLiteral("name"), QStringLiteral("Second"));
    duplicate.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    duplicate.insert(QStringLiteral("charsets"), eightCharsets());
    QJsonObject unnamed;
    unnamed.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    QJsonObject badMask;
    badMask.insert(QStringLiteral("name"), QStringLiteral("Bad mask"));
    badMask.insert(QStringLiteral("mask"), QStringLiteral("?x"));
    badMask.insert(QStringLiteral("charsets"), eightCharsets());
    QJsonObject badCharset;
    badCharset.insert(QStringLiteral("name"), QStringLiteral("Bad charset"));
    badCharset.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    badCharset.insert(QStringLiteral("charsets"), eightCharsets(QStringLiteral("?x")));
    QJsonObject good;
    good.insert(QStringLiteral("name"), QStringLiteral("Good"));
    good.insert(QStringLiteral("mask"), QStringLiteral("?l?1"));
    good.insert(QStringLiteral("charsets"), eightCharsets(QStringLiteral("?d")));

    QJsonObject values;
    values.insert(QStringLiteral("entries"),
                  QJsonArray{QStringLiteral("not an object"), unnamed, first, duplicate, badMask,
                             badCharset, good});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.status, StateFile::Status::Read);
    QCOMPARE(
        entryNames(result.entries),
        (QStringList{QStringLiteral("First"), QStringLiteral("Second"), QStringLiteral("Good")}));
    // The stored id is ignored as an unknown value and noted; the two
    // entries keep their own names. One note per skipped entry, plus the
    // non-object one, the unnamed entry and the two unknown-key notes.
    QCOMPARE(result.notes.size(), 6);
    QVERIFY(result.lossy);
}

void TestUserMaskLibrary::duplicateNamesAreRenamedOnLoad()
{
    const QString path = scratchFile(QStringLiteral("duplicate-names.json"));
    QJsonObject first;
    first.insert(QStringLiteral("name"), QStringLiteral("Same"));
    first.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    first.insert(QStringLiteral("charsets"), eightCharsets());
    QJsonObject second;
    second.insert(QStringLiteral("name"), QStringLiteral(" same "));
    second.insert(QStringLiteral("mask"), QStringLiteral("?l"));
    second.insert(QStringLiteral("charsets"), eightCharsets());
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{first, second});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(entryNames(result.entries),
             (QStringList{QStringLiteral("Same"), QStringLiteral("same (2)")}));
    QVERIFY(result.notes.join(QLatin1Char('\n')).contains(QStringLiteral("already used")));
    QVERIFY(result.lossy);
}

void TestUserMaskLibrary::charsetsArePaddedAndWrongTypesNoted()
{
    const QString path = scratchFile(QStringLiteral("wrong-types.json"));
    QJsonObject object;
    object.insert(QStringLiteral("name"), QStringLiteral("Mixed"));
    object.insert(QStringLiteral("mask"), QStringLiteral("?1?d"));
    object.insert(QStringLiteral("charsets"), QJsonArray{QStringLiteral("ab"), 5});
    object.insert(QStringLiteral("increment"), QStringLiteral("yes"));
    object.insert(QStringLiteral("example"), 7);
    object.insert(QStringLiteral("description"), 5);
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{object});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.entries.size(), 1);
    const MaskLibrary::Template &loaded = result.entries.first();
    QCOMPARE(loaded.charsets.at(0), QStringLiteral("ab"));
    QVERIFY(loaded.charsets.at(1).isEmpty());
    QVERIFY(!loaded.increment);
    QVERIFY(loaded.example.isEmpty());
    QVERIFY(loaded.description.isEmpty());

    const QString notes = result.notes.join(QLatin1Char('\n'));
    QVERIFY(notes.contains(QStringLiteral("instead of eight")));
    QVERIFY(notes.contains(QStringLiteral("wrong type")));
    QVERIFY(result.lossy);
}

void TestUserMaskLibrary::outOfRangeBoundsAreClamped()
{
    const QString path = scratchFile(QStringLiteral("clamped.json"));
    QJsonObject object;
    object.insert(QStringLiteral("name"), QStringLiteral("Clamped"));
    // The clamped minimum of 256 has to fit the mask for the entry to stay valid.
    object.insert(QStringLiteral("mask"),
                  QStringLiteral("?d").repeated(MaskLibrary::MaxMaskPositions));
    object.insert(QStringLiteral("increment"), true);
    object.insert(QStringLiteral("incrementMin"), 999);
    object.insert(QStringLiteral("incrementMax"), -5);

    // A fractional bound is a wrong type, not a silent 0; a huge one clamps.
    QJsonObject fractional;
    fractional.insert(QStringLiteral("name"), QStringLiteral("Fractional"));
    fractional.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    fractional.insert(QStringLiteral("increment"), true);
    fractional.insert(QStringLiteral("incrementMin"), 1.5);
    fractional.insert(QStringLiteral("incrementMax"), 1e30);
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{object, fractional});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.entries.size(), 2);
    QCOMPARE(result.entries.first().incrementMin, 256);
    QCOMPARE(result.entries.first().incrementMax, 0);
    QCOMPARE(result.entries.at(1).incrementMin, 0);
    QCOMPARE(result.entries.at(1).incrementMax, 256);
    const QString notes = result.notes.join(QLatin1Char('\n'));
    QVERIFY(notes.contains(QStringLiteral("clamped")));
    QVERIFY(notes.contains(QStringLiteral("not whole numbers")));
    QVERIFY(result.lossy);
}

void TestUserMaskLibrary::anInvertedIncrementRangeIsSkipped()
{
    const QString path = scratchFile(QStringLiteral("inverted.json"));
    QJsonObject object;
    object.insert(QStringLiteral("name"), QStringLiteral("Inverted"));
    object.insert(QStringLiteral("mask"), QStringLiteral("?d?d?d?d"));
    object.insert(QStringLiteral("increment"), true);
    object.insert(QStringLiteral("incrementMin"), 4);
    object.insert(QStringLiteral("incrementMax"), 2);
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{object});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QVERIFY(result.entries.isEmpty());
    QVERIFY(!result.notes.isEmpty());
    QVERIFY(result.lossy);
}

void TestUserMaskLibrary::anIncrementPastTheMaskIsRefused()
{
    QString error;
    MaskLibrary::Template shortMask = entry(QStringLiteral("Short"), QStringLiteral("?d?d"));
    shortMask.increment = true;
    shortMask.incrementMin = 5;
    shortMask.incrementMax = 8;
    QVERIFY(!UserMaskLibrary::validateEntry(shortMask, &error, QString()));
    QVERIFY(!error.isEmpty());

    shortMask.incrementMin = 2;
    QVERIFY2(UserMaskLibrary::validateEntry(shortMask, &error, QString()), qPrintable(error));
}

void TestUserMaskLibrary::validateExpandsEverySlot()
{
    QString error;
    // ?1 is not referenced, but hashcat expands every emitted -N.
    MaskLibrary::Template unused = entry(QStringLiteral("Unused"), QStringLiteral("?d"));
    unused.charsets.at(0) = QStringLiteral("?x");
    QVERIFY(!UserMaskLibrary::validateEntry(unused, &error, QString()));
    QVERIFY(!error.isEmpty());

    // A file-valued slot is unknown, not invalid.
    const QString file = scratchFile(QStringLiteral("charset.hcchr"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("abc")));
    MaskLibrary::Template fromFile = entry(QStringLiteral("File"), QStringLiteral("?1"));
    fromFile.charsets.at(0) = file;
    QVERIFY2(UserMaskLibrary::validateEntry(fromFile, &error, QString()), qPrintable(error));
}

void TestUserMaskLibrary::mergeImportsUnderUniqueNames()
{
    MaskLibrary::Template one = entry(QStringLiteral("One"), QStringLiteral("?d"));
    MaskLibrary::Template two = entry(QStringLiteral("Two"), QStringLiteral("?l"));

    MaskLibrary::Template sameName = entry(QStringLiteral("One"), QStringLiteral("?h"));
    MaskLibrary::Template otherCase = entry(QStringLiteral("  two "), QStringLiteral("?u"));
    MaskLibrary::Template fresh = entry(QStringLiteral("Three"), QStringLiteral("?s"));
    // A repeated name within the imported list gets its own suffix too.
    MaskLibrary::Template repeated = entry(QStringLiteral("Three"), QStringLiteral("?a"));
    MaskLibrary::Template secondFresh = entry(QStringLiteral("four"), QStringLiteral("?b"));

    const UserMaskLibrary::MergeResult result =
        UserMaskLibrary::merge({one, two}, {sameName, otherCase, fresh, repeated, secondFresh});

    // Nothing is dropped; colliding names get a suffix.
    QCOMPARE(result.imported, 5);
    QCOMPARE(result.entries.size(), 7);
    QCOMPARE(result.entries.at(0).title, QStringLiteral("One"));
    QCOMPARE(result.entries.at(1).title, QStringLiteral("Two"));
    QCOMPARE(result.entries.at(2).title, QStringLiteral("One (2)"));
    QCOMPARE(result.entries.at(3).title, QStringLiteral("two (2)"));
    QCOMPARE(result.entries.at(4).title, QStringLiteral("Three"));
    QCOMPARE(result.entries.at(5).title, QStringLiteral("Three (2)"));
    QCOMPARE(result.entries.at(6).title, QStringLiteral("four"));
    QCOMPARE(result.renamed.size(), 3);

    // Every name stays unique the way the dialog compares it.
    QSet<QString> names;
    for (const MaskLibrary::Template &imported : std::as_const(result.entries)) {
        const QString key = imported.title.trimmed().toCaseFolded();
        QVERIFY2(!names.contains(key), qPrintable(imported.title));
        names.insert(key);
    }
}

void TestUserMaskLibrary::percentReferencesInNamesStayLiteral()
{
    // A %2 in the user's name is text, not a placeholder for the suffix or
    // the charsets note.
    const UserMaskLibrary::MergeResult merged =
        UserMaskLibrary::merge({entry(QStringLiteral("%2"), QStringLiteral("?d"))},
                               {entry(QStringLiteral("%2"), QStringLiteral("?l"))});
    QCOMPARE(merged.entries.size(), 2);
    QCOMPARE(merged.entries.at(1).title, QStringLiteral("%2 (2)"));
    QCOMPARE(merged.renamed.size(), 1);
    QVERIFY(merged.renamed.first().contains(QStringLiteral("“%2 (2)”")));

    const QString path = scratchFile(QStringLiteral("percent-name.json"));
    QJsonObject object;
    object.insert(QStringLiteral("name"), QStringLiteral("%2"));
    object.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    object.insert(QStringLiteral("charsets"), QJsonArray{QStringLiteral("?d")});
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{object});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult loaded = UserMaskLibrary::load(path, QString());
    QCOMPARE(loaded.entries.size(), 1);
    QCOMPARE(loaded.entries.first().title, QStringLiteral("%2"));
    const QString notes = loaded.notes.join(QLatin1Char('\n'));
    QVERIFY2(notes.contains(QStringLiteral("Entry “%2” has 1 charsets")), qPrintable(notes));
}

void TestUserMaskLibrary::storeEditsKeepNamesUnique()
{
    const QString path = scratchFile(QStringLiteral("store-edits.json"));
    QFile::remove(path);
    MaskLibraryStore store(path, QString());
    QString error;

    MaskLibrary::Template first = entry(QStringLiteral("First"), QStringLiteral("?d"));
    first.example = QStringLiteral("1");
    first.description = QStringLiteral("First description");
    QVERIFY2(store.add(first, &error), qPrintable(error));
    QCOMPARE(store.entries().first().description, first.description);
    QVERIFY(!store.add(entry(QStringLiteral(" FIRST "), QStringLiteral("?l")), &error));
    QVERIFY(error.contains(QStringLiteral("already exists")));
    // A blank name would be dropped by the next load, so it is refused here.
    QVERIFY(!store.add(entry(QStringLiteral("   "), QStringLiteral("?l")), &error));
    QVERIFY(error.contains(QStringLiteral("needs a name")));
    QVERIFY(store.add(entry(QStringLiteral("Second"), QStringLiteral("?l")), &error));

    // An update keeps the name, and the stored example while the preset it
    // describes is unchanged.
    MaskLibrary::Template renamedUpdate = entry(QStringLiteral("ignored"), QStringLiteral("?d"));
    renamedUpdate.description = QStringLiteral("Updated description");
    QVERIFY(store.update(QStringLiteral("first"), renamedUpdate, &error));
    QCOMPARE(store.entries().at(0).title, QStringLiteral("First"));
    QCOMPARE(store.entries().at(0).description, renamedUpdate.description);
    QCOMPARE(store.entries().at(0).example, QStringLiteral("1"));
    // Changing the mask drops an example that may no longer fit it.
    QVERIFY(store.update(QStringLiteral("First"),
                         entry(QStringLiteral("First"), QStringLiteral("?h")), &error));
    QVERIFY(store.entries().at(0).example.isEmpty());
    QVERIFY(store.entries().at(0).description.isEmpty());
    QVERIFY(store.update(QStringLiteral("First"),
                         entry(QStringLiteral("First"), QStringLiteral("?l")), &error));

    // Its own name in another case is a rename, another entry's is not.
    QVERIFY(store.rename(QStringLiteral("First"), QStringLiteral("FIRST"), &error));
    QVERIFY(!store.rename(QStringLiteral("FIRST"), QStringLiteral("second"), &error));
    QVERIFY(!store.rename(QStringLiteral("FIRST"), QStringLiteral("  "), &error));
    QCOMPARE(store.entries().at(0).title, QStringLiteral("FIRST"));
    QVERIFY(!store.rename(QStringLiteral("Gone"), QStringLiteral("Third"), &error));
    QVERIFY(!store.remove(QStringLiteral("Gone"), &error));
    QVERIFY(store.remove(QStringLiteral("Second"), &error));

    const UserMaskLibrary::LoadResult loaded = UserMaskLibrary::load(path, QString());
    QCOMPARE(entryNames(loaded.entries), QStringList{QStringLiteral("FIRST")});
}

void TestUserMaskLibrary::storeImportReportsWhatItMerged()
{
    const QString other = scratchFile(QStringLiteral("store-import-source.json"));
    QString error;
    QVERIFY(
        UserMaskLibrary::save(other, {entry(QStringLiteral("One"), QStringLiteral("?d"))}, &error));
    const QString path = scratchFile(QStringLiteral("store-import-target.json"));
    QFile::remove(path);
    MaskLibraryStore store(path, QString());

    std::optional<QStringList> report = store.importFile(other, &error);
    if (!report) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(report->first(), QStringLiteral("1 template imported."));

    report = store.importFile(other, &error);
    if (!report) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(report->size(), 2);
    QCOMPARE(entryNames(store.entries()),
             (QStringList{QStringLiteral("One"), QStringLiteral("One (2)")}));

    QVERIFY(!store.importFile(path, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("itself")));
    QCOMPARE(store.entries().size(), 2);

    // A hard link is the same library file.
    const QString hardLink = scratchFile(QStringLiteral("store-import-hardlink.json"));
    QFile::remove(hardLink);
    std::error_code linkError;
    std::filesystem::create_hard_link(path.toStdString(), hardLink.toStdString(), linkError);
    QVERIFY2(!linkError, linkError.message().c_str());
    QVERIFY(!store.importFile(hardLink, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("itself")));
    QCOMPARE(store.entries().size(), 2);
    QFile::remove(hardLink);

    const QString missing = scratchFile(QStringLiteral("missing-import-source.json"));
    QFile::remove(missing);
    QVERIFY(!store.importFile(missing, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("does not exist")));
    QVERIFY(!store.importFile(TestEnvironment::scratchDir().path(), &error).has_value());
    QVERIFY(error.contains(QStringLiteral("not a file")));
    QCOMPARE(store.entries().size(), 2);
}

void TestUserMaskLibrary::storeImportOfAnEmptyLibraryWritesNothing()
{
    const QString empty = scratchFile(QStringLiteral("store-import-empty-source.json"));
    QString error;
    QVERIFY(UserMaskLibrary::save(empty, {}, &error));

    const QString path = scratchFile(QStringLiteral("store-import-empty-target.json"));
    QFile::remove(path);
    MaskLibraryStore store(path, QString());

    const std::optional<QStringList> report = store.importFile(empty, &error);
    if (!report) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(report->contains(QStringLiteral("0 templates imported.")));
    QVERIFY(store.entries().isEmpty());
    // No entry merged, so the store file is not created.
    QVERIFY(!QFile::exists(path));
}

void TestUserMaskLibrary::storeFailuresAllowNoErrorOutput()
{
    const QString path = scratchFile(QStringLiteral("store-no-error.json"));
    QFile::remove(path);
    MaskLibraryStore store(path, QString());

    const MaskLibrary::Template first = entry(QStringLiteral("First"), QStringLiteral("?d"));
    QVERIFY(store.add(first, nullptr));
    QVERIFY(!store.add(first, nullptr));
    QVERIFY(!store.update(QStringLiteral("Gone"), first, nullptr));
    QVERIFY(!store.rename(QStringLiteral("Gone"), QStringLiteral("Other"), nullptr));
    QVERIFY(!store.remove(QStringLiteral("Gone"), nullptr));

    const QString malformed = scratchFile(QStringLiteral("store-no-error-malformed.json"));
    QVERIFY(TestEnvironment::writeFile(malformed, QByteArray("not json")));
    QVERIFY(!store.importFile(malformed, nullptr).has_value());

    MaskLibraryStore readOnly(malformed, QString());
    QVERIFY(readOnly.isReadOnly());
    QVERIFY(!readOnly.add(first, nullptr));
}

void TestUserMaskLibrary::saveValidatesEntriesAndMaskPaths()
{
    const QString path = scratchFile(QStringLiteral("validate-on-save.json"));
    QFile::remove(path);
    QString error;
    QVERIFY(
        !UserMaskLibrary::save(path, {entry(QStringLiteral("Bad"), QStringLiteral("?x"))}, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFile::exists(path));

    // A value naming an existing file is not a template mask.
    const QString file = scratchFile(QStringLiteral("template-mask-path.hcmask"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("?d\n")));
    QVERIFY(!UserMaskLibrary::save(path, {entry(QStringLiteral("Path"), file)}, &error));
    QVERIFY(!QFile::exists(path));
    QVERIFY(
        !UserMaskLibrary::validateEntry(entry(QStringLiteral("Path"), file), &error, QString()));
}

void TestUserMaskLibrary::unknownSectionKeysAreNotedAsLossy()
{
    const QString path = scratchFile(QStringLiteral("unknown-section-key.json"));
    QJsonObject object;
    object.insert(QStringLiteral("name"), QStringLiteral("One"));
    object.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    object.insert(QStringLiteral("charsets"), eightCharsets());
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{object});
    values.insert(QStringLiteral("future"), 1);
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.entries.size(), 1);
    QVERIFY(result.lossy);
    QVERIFY(result.notes.join(QLatin1Char('\n')).contains(QStringLiteral("unknown")));
}

void TestUserMaskLibrary::storeNormalizesIncrementOffPresetsAndKeepsExamples()
{
    // A hand-edited entry with increment off and stale bounds: the bounds are
    // meaningless and are normalized on load and on store edits.
    const QString path = scratchFile(QStringLiteral("normalize-bounds.json"));
    QJsonObject object;
    object.insert(QStringLiteral("name"), QStringLiteral("Stale"));
    object.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    object.insert(QStringLiteral("example"), QStringLiteral("1"));
    object.insert(QStringLiteral("increment"), false);
    object.insert(QStringLiteral("incrementMin"), 5);
    object.insert(QStringLiteral("incrementMax"), 6);
    object.insert(QStringLiteral("incrementInverse"), true);
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{object});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult loaded = UserMaskLibrary::load(path, QString());
    QCOMPARE(loaded.entries.size(), 1);
    QVERIFY(!loaded.entries.first().increment);
    QCOMPARE(loaded.entries.first().incrementMin, 0);
    QCOMPARE(loaded.entries.first().incrementMax, 0);
    QVERIFY(!loaded.entries.first().incrementInverse);
    QCOMPARE(loaded.entries.first().example, QStringLiteral("1"));
    QVERIFY(loaded.lossy);
    QVERIFY(loaded.notes.join(QLatin1Char('\n')).contains(QStringLiteral("incrementing is off")));

    MaskLibraryStore store(path, QString());
    MaskLibrary::Template replacement = entry(QStringLiteral("Stale"), QStringLiteral("?d"));
    replacement.description = QStringLiteral("Edited");
    QString error;
    QVERIFY2(store.update(QStringLiteral("Stale"), replacement, &error), qPrintable(error));
    QCOMPARE(store.entries().first().example, QStringLiteral("1"));
    QCOMPARE(store.entries().first().incrementMin, 0);
    QVERIFY(QFile::exists(path + QStringLiteral(".bak")));

    // add() normalizes its input too.
    MaskLibrary::Template stale = entry(QStringLiteral("Added"), QStringLiteral("?d"));
    stale.incrementMin = 7;
    stale.incrementMax = 8;
    stale.incrementInverse = true;
    QVERIFY2(store.add(stale, &error), qPrintable(error));
    const auto added = std::find_if(
        store.entries().cbegin(), store.entries().cend(),
        [](const MaskLibrary::Template &item) { return item.title == QStringLiteral("Added"); });
    QVERIFY(added != store.entries().cend());
    QCOMPARE(added->incrementMin, 0);
    QCOMPARE(added->incrementMax, 0);
    QVERIFY(!added->incrementInverse);
}

void TestUserMaskLibrary::missingCharsetFilesAreNotedOnLoad()
{
    const QString path = scratchFile(QStringLiteral("missing-charset-file.json"));
    QJsonObject object;
    object.insert(QStringLiteral("name"), QStringLiteral("Path charset"));
    object.insert(QStringLiteral("mask"), QStringLiteral("?1"));
    const QString missing = scratchFile(QStringLiteral("no-such-vowels.hcchr"));
    QFile::remove(missing);
    object.insert(QStringLiteral("charsets"), eightCharsets(QDir::toNativeSeparators(missing)));
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{object});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QVERIFY(writeDocument(path, section));

    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, QString());
    QCOMPARE(result.entries.size(), 1);
    QVERIFY(result.lossy);
    const QString notes = result.notes.join(QLatin1Char('\n'));
    QVERIFY(notes.contains(QStringLiteral("missing file")));
    QVERIFY(notes.contains(QStringLiteral("inline charset text")));

    // An existing file is a legitimate charset file and produces no note.
    const QString existing = scratchFile(QStringLiteral("vowels.hcchr"));
    QVERIFY(TestEnvironment::writeFile(existing, QByteArrayLiteral("aeiou\n")));
    QJsonObject present = object;
    present.insert(QStringLiteral("charsets"), eightCharsets(existing));
    values.insert(QStringLiteral("entries"), QJsonArray{present});
    section.insert(QStringLiteral("values"), values);
    const QString presentPath = scratchFile(QStringLiteral("present-charset-file.json"));
    QVERIFY(writeDocument(presentPath, section));
    const UserMaskLibrary::LoadResult presentResult = UserMaskLibrary::load(presentPath, QString());
    QCOMPARE(presentResult.entries.size(), 1);
    QVERIFY(!presentResult.lossy);
    QVERIFY(!presentResult.notes.join(QLatin1Char('\n')).contains(QStringLiteral("missing file")));

    // A slash in an inline charset is not a file path.
    QJsonObject inlineEntry = object;
    inlineEntry.insert(QStringLiteral("name"), QStringLiteral("Inline slash"));
    inlineEntry.insert(QStringLiteral("charsets"), eightCharsets(QStringLiteral("abc/def")));
    values.insert(QStringLiteral("entries"), QJsonArray{inlineEntry});
    section.insert(QStringLiteral("values"), values);
    const QString inlinePath = scratchFile(QStringLiteral("inline-slash.json"));
    QVERIFY(writeDocument(inlinePath, section));
    const UserMaskLibrary::LoadResult inlineResult = UserMaskLibrary::load(inlinePath, QString());
    QCOMPARE(inlineResult.entries.size(), 1);
    QVERIFY(!inlineResult.lossy);
    QVERIFY(!inlineResult.notes.join(QLatin1Char('\n')).contains(QStringLiteral("missing file")));

    // Hashcat's token-set suffix is recognized as a file-like value.
    QJsonObject tokenEntry = object;
    tokenEntry.insert(QStringLiteral("name"), QStringLiteral("Token set"));
    tokenEntry.insert(QStringLiteral("charsets"),
                      eightCharsets(QStringLiteral("french-missing.tokenset")));
    values.insert(QStringLiteral("entries"), QJsonArray{tokenEntry});
    section.insert(QStringLiteral("values"), values);
    const QString tokenPath = scratchFile(QStringLiteral("missing-tokenset.json"));
    QVERIFY(writeDocument(tokenPath, section));
    const UserMaskLibrary::LoadResult tokenResult = UserMaskLibrary::load(tokenPath, QString());
    QCOMPARE(tokenResult.entries.size(), 1);
    QVERIFY(tokenResult.lossy);
    QVERIFY(tokenResult.notes.join(QLatin1Char('\n')).contains(QStringLiteral("missing file")));
}

void TestUserMaskLibrary::exportRejectsReadOnlyAndOwnPath()
{
    const QString malformed = scratchFile(QStringLiteral("export-readonly.json"));
    QVERIFY(TestEnvironment::writeFile(malformed, QByteArrayLiteral("not json")));
    MaskLibraryStore readOnly(malformed, QString());
    QVERIFY(readOnly.isReadOnly());
    const QString target = scratchFile(QStringLiteral("export-readonly-target.json"));
    QFile::remove(target);
    QString error;
    QVERIFY(!readOnly.exportFile(target, &error));
    QVERIFY(error.contains(QStringLiteral("exported")));
    QVERIFY(!QFile::exists(target));

    const QString path = scratchFile(QStringLiteral("export-own.json"));
    QFile::remove(path);
    MaskLibraryStore store(path, QString());
    QVERIFY2(store.add(entry(QStringLiteral("One"), QStringLiteral("?d")), &error),
             qPrintable(error));
    const QByteArray before = fileContents(path);
    QVERIFY(!store.exportFile(QString(), &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!store.exportFile(path, &error));
    QVERIFY(error.contains(QStringLiteral("different file")));
    QCOMPARE(fileContents(path), before);

    const QString hardLink = scratchFile(QStringLiteral("export-hardlink.json"));
    QFile::remove(hardLink);
    std::error_code linkError;
    std::filesystem::create_hard_link(path.toStdString(), hardLink.toStdString(), linkError);
    QVERIFY2(!linkError, linkError.message().c_str());
    QVERIFY(!store.exportFile(hardLink, &error));
    QVERIFY(error.contains(QStringLiteral("different file")));
    QFile::remove(hardLink);

    // A symlink pointing at the future store path counts as the same file.
    const QString futureStore = scratchFile(QStringLiteral("future-export-store.json"));
    const QString futureLink = scratchFile(QStringLiteral("future-export-link.json"));
    QFile::remove(futureStore);
    QFile::remove(futureLink);
    QVERIFY(QFile::link(futureStore, futureLink));
    MaskLibraryStore future(futureStore, QString());
    QVERIFY(!future.exportFile(futureLink, &error));
    QVERIFY(!QFile::exists(futureStore));
}

void TestUserMaskLibrary::readOnlyStoreRefusesImport()
{
    const QString malformed = scratchFile(QStringLiteral("import-readonly.json"));
    QVERIFY(TestEnvironment::writeFile(malformed, QByteArrayLiteral("not json")));
    const QByteArray before = fileContents(malformed);
    MaskLibraryStore store(malformed, QString());

    const QString source = scratchFile(QStringLiteral("import-readonly-source.json"));
    QString error;
    QVERIFY2(UserMaskLibrary::save(source, {}, &error), qPrintable(error));
    QVERIFY(!store.importFile(source, &error).has_value());
    QVERIFY(error.contains(QStringLiteral("imported")));
    QCOMPARE(fileContents(malformed), before);
}

int main(int argc, char *argv[])
{
    TestUserMaskLibrary test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_usermasklibrary.moc"
