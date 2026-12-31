/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "usermasklibrary.h"

#include "appconstants.h"
#include "fileutils.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <utility>

namespace
{
// The entry keys are part of the library file format.
constexpr QLatin1StringView EntriesKey("entries");
constexpr QLatin1StringView NameKey("name");
constexpr QLatin1StringView DescriptionKey("description");
constexpr QLatin1StringView MaskKey("mask");
constexpr QLatin1StringView CharsetsKey("charsets");
constexpr QLatin1StringView IncrementKey("increment");
constexpr QLatin1StringView IncrementMinKey("incrementMin");
constexpr QLatin1StringView IncrementMaxKey("incrementMax");
constexpr QLatin1StringView IncrementInverseKey("incrementInverse");
constexpr QLatin1StringView ExampleKey("example");

// The spin-box range of the increment bounds.
constexpr int MinIncrementBound = 0;
constexpr int MaxIncrementBound = MaskLibrary::MaxMaskPositions;

QStringList unknownKeys(const QJsonObject &object, const QStringList &known)
{
    QStringList result;
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (!known.contains(it.key())) {
            result << it.key();
        }
    }
    return result;
}

// The identity of an entry is its name, compared the way the dialog compares
// it: trimmed and case-insensitive.
QString nameKey(const QString &name)
{
    return name.trimmed().toCaseFolded();
}

void setError(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
}

// A name no entry uses yet: the name itself, or "name (2)", "name (3)", …
QString uniqueName(const QString &name, const QSet<QString> &used)
{
    const QString base = name.trimmed();
    QString candidate = base;
    int counter = 2;
    while (used.contains(nameKey(candidate))) {
        candidate = QStringLiteral("%1 (%2)").arg(base, QString::number(counter++));
    }
    return candidate;
}

MaskLibrary::Template normalizedEntry(MaskLibrary::Template entry)
{
    static_cast<MaskLibrary::Preset &>(entry) =
        static_cast<const MaskLibrary::Preset &>(entry).normalized();
    return entry;
}

QString fileIdentity(const QFileInfo &info)
{
    QString path = info.absoluteFilePath();
    if (info.isSymLink()) {
        const QString target = info.symLinkTarget();
        if (!target.isEmpty()) {
            const QFileInfo targetInfo(target);
            path = targetInfo.isAbsolute() ? target : QDir(info.absolutePath()).filePath(target);
        }
    }
    const QFileInfo resolved(path);
    const QString canonical = resolved.canonicalFilePath();
    return QDir::cleanPath(canonical.isEmpty() ? resolved.absoluteFilePath() : canonical);
}

std::filesystem::path nativePath(const QString &path)
{
#ifdef Q_OS_WIN
    return std::filesystem::path(path.toStdWString());
#else
    return std::filesystem::path(QFile::encodeName(path).constData());
#endif
}

bool sameFile(const QFileInfo &first, const QFileInfo &second)
{
    if (fileIdentity(first) == fileIdentity(second)) {
        return true;
    }
    // Hard links share an inode but not a path.
    if (!first.exists() || !second.exists()) {
        return false;
    }
    std::error_code error;
    return std::filesystem::equivalent(nativePath(first.absoluteFilePath()),
                                       nativePath(second.absoluteFilePath()), error)
           && !error;
}

bool looksLikeCharsetFile(const QString &value)
{
    const QString trimmed = value.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }
    const QString suffix = QFileInfo(trimmed).suffix().toLower();
    return suffix == AppConstants::Files::CharsetFileSuffix
           || suffix == AppConstants::Files::TokenSetFileSuffix;
}

} // namespace

UserMaskLibrary::LoadResult UserMaskLibrary::load(const QString &path,
                                                  const QString &resolvedHashcatPath)
{
    LoadResult result;

    // A fresh install has no file: an empty library that can be written.
    if (!QFile::exists(path)) {
        result.status = StateFile::Status::Read;
        return result;
    }

    const StateFile::Document document = StateFile::readDocument(
        path, AppConstants::FileSections::MaskLibrary, AppConstants::MaskLibrary::Version);
    result.status = document.status;
    if (document.status == StateFile::Status::Unreadable) {
        result.error = document.error;
        return result;
    }
    if (document.status == StateFile::Status::Newer) {
        // readDocument leaves error empty for a newer file; the values are
        // ignored even though the document carries them.
        result.error =
            StateFile::newerVersionNote(document.version, AppConstants::MaskLibrary::Version);
        return result;
    }
    result.notes = StateFile::versionNotes(document.version, AppConstants::MaskLibrary::Version,
                                           document.otherSections);

    const QJsonValue entriesValue = document.values.value(EntriesKey);
    if (!entriesValue.isArray()) {
        // An existing file without an entry list is malformed, not empty.
        result.status = StateFile::Status::Unreadable;
        result.error = tr("The mask library file does not contain an entry list.");
        return result;
    }
    const QStringList unknownSectionKeys =
        unknownKeys(document.values, {QString::fromLatin1(EntriesKey)});
    if (!unknownSectionKeys.isEmpty()) {
        result.notes << tr("The mask library holds unknown values that were ignored: %1.")
                            .arg(unknownSectionKeys.join(QStringLiteral(", ")));
    }

    QSet<QString> usedNames;
    const QJsonArray array = entriesValue.toArray();
    for (const auto &value : array) {
        if (!value.isObject()) {
            result.notes << tr("An entry in the mask library is not an object and was skipped.");
            continue;
        }
        const QJsonObject object = value.toObject();

        MaskLibrary::Template entry;
        entry.title = object.value(NameKey).toString().trimmed();
        if (entry.title.isEmpty()) {
            result.notes << tr("An entry without a name was skipped.");
            continue;
        }

        const QStringList unknownEntryKeys = unknownKeys(
            object, {QString::fromLatin1(NameKey), QString::fromLatin1(DescriptionKey),
                     QString::fromLatin1(MaskKey), QString::fromLatin1(CharsetsKey),
                     QString::fromLatin1(IncrementKey), QString::fromLatin1(IncrementMinKey),
                     QString::fromLatin1(IncrementMaxKey), QString::fromLatin1(IncrementInverseKey),
                     QString::fromLatin1(ExampleKey)});
        if (!unknownEntryKeys.isEmpty()) {
            result.notes << tr("Entry “%1” holds unknown values that were ignored: %2.")
                                .arg(entry.title, unknownEntryKeys.join(QStringLiteral(", ")));
        }

        entry.mask = object.value(MaskKey).toString();

        QStringList wrongTypes;
        const auto noteWrongType = [&wrongTypes](const QString &key) {
            if (!wrongTypes.contains(key)) {
                wrongTypes << key;
            }
        };
        const QJsonValue charsetsValue = object.value(CharsetsKey);
        if (!charsetsValue.isArray()) {
            result.notes << tr("Entry “%1” has no charset list; eight empty charsets were used.")
                                .arg(entry.title);
        } else {
            const QJsonArray charsetArray = charsetsValue.toArray();
            if (charsetArray.size() != static_cast<qsizetype>(entry.charsets.size())) {
                result.notes << tr("Entry “%1” has %2 charsets instead of eight; the list was "
                                   "padded or truncated.")
                                    .arg(entry.title, QString::number(charsetArray.size()));
            }
            const qsizetype count = std::min<qsizetype>(charsetArray.size(), entry.charsets.size());
            for (qsizetype i = 0; i < count; ++i) {
                if (charsetArray.at(i).isString()) {
                    entry.charsets.at(i) = charsetArray.at(i).toString();
                } else {
                    noteWrongType(CharsetsKey);
                }
            }
        }

        const QJsonValue incrementValue = object.value(IncrementKey);
        if (incrementValue.isBool()) {
            entry.increment = incrementValue.toBool();
        } else if (!incrementValue.isUndefined()) {
            noteWrongType(IncrementKey);
        }

        QStringList clamped;
        QStringList fractionalBounds;
        const auto readBound = [&object, &noteWrongType, &clamped,
                                &fractionalBounds](const QString &key, int *target) {
            const QJsonValue value = object.value(key);
            if (value.isUndefined()) {
                return;
            }
            if (!value.isDouble()) {
                noteWrongType(key);
                return;
            }
            const double number = value.toDouble();
            if (std::floor(number) != number) {
                // 1.5 is not a bound; toInt() would silently make it 0.
                fractionalBounds << key;
                return;
            }
            *target = static_cast<int>(
                std::clamp(number, double(MinIncrementBound), double(MaxIncrementBound)));
            if (number != *target) {
                clamped << key;
            }
        };
        readBound(IncrementMinKey, &entry.incrementMin);
        readBound(IncrementMaxKey, &entry.incrementMax);

        const QJsonValue inverseValue = object.value(IncrementInverseKey);
        if (inverseValue.isBool()) {
            entry.incrementInverse = inverseValue.toBool();
        } else if (!inverseValue.isUndefined()) {
            noteWrongType(IncrementInverseKey);
        }

        const QJsonValue exampleValue = object.value(ExampleKey);
        if (exampleValue.isString()) {
            entry.example = exampleValue.toString();
        } else if (!exampleValue.isUndefined()) {
            noteWrongType(ExampleKey);
        }

        const QJsonValue descriptionValue = object.value(DescriptionKey);
        if (descriptionValue.isString()) {
            entry.description = descriptionValue.toString();
        } else if (!descriptionValue.isUndefined()) {
            noteWrongType(DescriptionKey);
        }

        if (!wrongTypes.isEmpty()) {
            result.notes << tr("Entry “%1”: %2 The ignored values kept their defaults.")
                                .arg(entry.title, StateFile::wrongTypeValuesNote(wrongTypes));
        }
        if (!clamped.isEmpty()) {
            result.notes
                << tr("Entry “%1”: %2").arg(entry.title, StateFile::clampedValuesNote(clamped));
        }
        if (!fractionalBounds.isEmpty()) {
            result.notes << tr("Entry “%1”: values that are not whole numbers were ignored "
                               "and their defaults were used: %2.")
                                .arg(entry.title, fractionalBounds.join(QStringLiteral(", ")));
        }
        const bool hadIncrementOffBounds =
            !entry.increment
            && (entry.incrementMin != 0 || entry.incrementMax != 0 || entry.incrementInverse);
        entry = normalizedEntry(entry);
        if (hadIncrementOffBounds) {
            result.notes << tr("Entry “%1”: increment bounds were reset because incrementing is "
                               "off.")
                                .arg(entry.title);
        }
        QString error;
        if (!validateEntry(entry, &error, resolvedHashcatPath)) {
            result.notes << tr("Entry “%1” was skipped: %2").arg(entry.title, error);
            continue;
        }

        for (int i = 0; std::cmp_less(i, entry.charsets.size()); ++i) {
            const QString &value = entry.charsets.at(i);
            if (looksLikeCharsetFile(value)
                && !MaskLibrary::pathState(value, resolvedHashcatPath).exists) {
                result.notes << tr("Entry “%1”: charset %2 names the missing file “%3”; it will "
                                   "be read as inline charset text.")
                                    .arg(entry.title, QString::number(i + 1),
                                         QDir::toNativeSeparators(value));
            }
        }

        // The name is the entry's identity; a duplicate from a hand-edited
        // file is repaired instead of dropped.
        const QString originalName = entry.title;
        if (usedNames.contains(nameKey(entry.title))) {
            entry.title = uniqueName(entry.title, usedNames);
            result.notes << tr("Entry “%1” had a name that was already used; it was renamed to "
                               "“%2”.")
                                .arg(originalName, entry.title);
        }
        usedNames.insert(nameKey(entry.title));
        result.entries.append(entry);
    }

    // Every load note records content that was dropped, repaired, renamed or
    // carried over from another format version.
    result.lossy = !result.notes.isEmpty();
    return result;
}

bool UserMaskLibrary::save(const QString &path, const QList<MaskLibrary::Template> &entries,
                           QString *errorMessage, const QString &resolvedHashcatPath)
{
    for (const MaskLibrary::Template &entry : entries) {
        QString error;
        if (!validateEntry(entry, &error, resolvedHashcatPath)) {
            if (errorMessage) {
                *errorMessage = tr("Template “%1” cannot be saved: %2").arg(entry.title, error);
            }
            return false;
        }
    }

    // AppDataLocation may not exist yet on a fresh profile; StateFile::write()
    // does not create it.
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        if (errorMessage) {
            *errorMessage =
                tr("Could not create the folder “%1”.").arg(QFileInfo(path).absolutePath());
        }
        return false;
    }

    QJsonArray array;
    for (const MaskLibrary::Template &entry : entries) {
        QJsonObject object;
        object.insert(NameKey, entry.title);
        if (!entry.description.isEmpty()) {
            object.insert(DescriptionKey, entry.description);
        }
        object.insert(MaskKey, entry.mask);
        QJsonArray charsets;
        for (const QString &charset : entry.charsets) {
            charsets.append(charset);
        }
        object.insert(CharsetsKey, charsets);
        object.insert(IncrementKey, entry.increment);
        object.insert(IncrementMinKey, entry.incrementMin);
        object.insert(IncrementMaxKey, entry.incrementMax);
        object.insert(IncrementInverseKey, entry.incrementInverse);
        if (!entry.example.isEmpty()) {
            object.insert(ExampleKey, entry.example);
        }
        array.append(object);
    }

    QJsonObject values;
    values.insert(EntriesKey, array);
    return StateFile::write(path, AppConstants::FileSections::MaskLibrary,
                            AppConstants::MaskLibrary::Version, values, errorMessage);
}

bool UserMaskLibrary::backup(const QString &path, QString *backupPath, QString *errorMessage)
{
    if (backupPath) {
        backupPath->clear();
    }
    if (errorMessage) {
        errorMessage->clear();
    }
    if (!QFile::exists(path)) {
        return true;
    }
    const QString backup = uniqueBackupPath(path);
    if (!QFile::copy(path, backup)) {
        if (errorMessage) {
            *errorMessage =
                tr("Could not back up “%1” to “%2”.")
                    .arg(QDir::toNativeSeparators(path), QDir::toNativeSeparators(backup));
        }
        return false;
    }
    if (backupPath) {
        *backupPath = backup;
    }
    return true;
}

UserMaskLibrary::MergeResult UserMaskLibrary::merge(const QList<MaskLibrary::Template> &local,
                                                    const QList<MaskLibrary::Template> &imported)
{
    MergeResult result;
    result.entries = local;

    QSet<QString> names;
    for (const MaskLibrary::Template &entry : local) {
        names.insert(nameKey(entry.title));
    }

    for (MaskLibrary::Template entry : imported) {
        // Nothing is dropped: a name that already exists gets a suffix, and
        // the summary says so.
        if (names.contains(nameKey(entry.title))) {
            const QString original = entry.title;
            entry.title = uniqueName(entry.title, names);
            result.renamed << tr("“%1” was renamed to “%2”.").arg(original, entry.title);
        }
        names.insert(nameKey(entry.title));
        result.entries.append(entry);
        ++result.imported;
    }
    return result;
}

bool UserMaskLibrary::validateEntry(const MaskLibrary::Template &entry, QString *error,
                                    const QString &resolvedHashcatPath)
{
    const auto fail = [error](const QString &text) {
        if (error) {
            *error = text;
        }
        return false;
    };
    if (error) {
        error->clear();
    }

    // Entries apply as literal masks without --hex-charset.
    const MaskLibrary::Preset &preset = entry;
    const MaskLibrary::ValidationOptions options = MaskLibrary::validationOptions(
        AttackMode::BruteForce, false, resolvedHashcatPath, /*literalMaskOnly=*/true);
    const MaskLibrary::ValidationResult validation = MaskLibrary::validatePreset(preset, options);
    if (!validation.ok()) {
        return fail(validation.message);
    }
    return true;
}

MaskLibraryStore::MaskLibraryStore(QString path, QString resolvedHashcatPath)
    : m_path(std::move(path)), m_hashcatPath(std::move(resolvedHashcatPath))
{
    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(m_path, m_hashcatPath);
    m_entries = result.entries;
    m_readOnly =
        result.status == StateFile::Status::Newer || result.status == StateFile::Status::Unreadable;
    m_lossy = result.lossy;
    if (m_readOnly) {
        m_readOnlyError = result.error;
        m_note = tr("The mask library file “%1” cannot be used, so templates cannot be saved "
                    "this session: %2")
                     .arg(QDir::toNativeSeparators(m_path), result.error);
        return;
    }
    QStringList lines = result.notes;
    if (m_lossy) {
        lines << tr("Saving changes keeps a backup of the original file.");
    }
    m_note = lines.join(QLatin1Char('\n'));
}

qsizetype MaskLibraryStore::indexOf(const QString &name) const
{
    const QString key = nameKey(name);
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        if (nameKey(m_entries.at(i).title) == key) {
            return i;
        }
    }
    return -1;
}

bool MaskLibraryStore::add(const MaskLibrary::Template &entry, QString *error)
{
    const QString title = entry.title.trimmed();
    if (title.isEmpty()) {
        setError(error, tr("A template needs a name."));
        return false;
    }
    if (indexOf(title) >= 0) {
        setError(error, tr("A template named “%1” already exists.").arg(title));
        return false;
    }
    MaskLibrary::Template normalized = normalizedEntry(entry);
    normalized.title = title;
    // The file must only ever hold entries hashcat can expand.
    if (!UserMaskLibrary::validateEntry(normalized, error, m_hashcatPath)) {
        return false;
    }
    QList<MaskLibrary::Template> entries = m_entries;
    entries.append(normalized);
    return commit(entries, error);
}

bool MaskLibraryStore::update(const QString &name, const MaskLibrary::Template &entry,
                              QString *error)
{
    const qsizetype index = indexOf(name);
    if (index < 0) {
        setError(error, tr("The template “%1” no longer exists.").arg(name));
        return false;
    }
    const MaskLibrary::Template &stored = m_entries.at(index);
    MaskLibrary::Template replacement = normalizedEntry(entry);
    replacement.title = stored.title;
    // The builder has no example field: keep the stored one only while the
    // preset it describes is unchanged, otherwise it could be impossible.
    const MaskLibrary::Preset storedPreset =
        static_cast<const MaskLibrary::Preset &>(stored).normalized();
    const MaskLibrary::Preset replacementPreset =
        static_cast<const MaskLibrary::Preset &>(replacement).normalized();
    if (replacement.example.isEmpty() && storedPreset == replacementPreset) {
        replacement.example = stored.example;
    }
    if (!UserMaskLibrary::validateEntry(replacement, error, m_hashcatPath)) {
        return false;
    }
    QList<MaskLibrary::Template> entries = m_entries;
    entries[index] = replacement;
    return commit(entries, error);
}

bool MaskLibraryStore::rename(const QString &name, const QString &newName, QString *error)
{
    const QString title = newName.trimmed();
    if (title.isEmpty()) {
        setError(error, tr("A template needs a name."));
        return false;
    }
    const qsizetype index = indexOf(name);
    if (index < 0) {
        setError(error, tr("The template “%1” no longer exists.").arg(name));
        return false;
    }
    const qsizetype taken = indexOf(title);
    if (taken >= 0 && taken != index) {
        setError(error, tr("A template named “%1” already exists.").arg(title));
        return false;
    }
    QList<MaskLibrary::Template> entries = m_entries;
    entries[index].title = title;
    return commit(entries, error);
}

bool MaskLibraryStore::remove(const QString &name, QString *error)
{
    const qsizetype index = indexOf(name);
    if (index < 0) {
        setError(error, tr("The template “%1” no longer exists.").arg(name));
        return false;
    }
    QList<MaskLibrary::Template> entries = m_entries;
    entries.removeAt(index);
    return commit(entries, error);
}

std::optional<QStringList> MaskLibraryStore::importFile(const QString &path, QString *error)
{
    if (m_readOnly) {
        setError(error, tr("The mask library file “%1” cannot be used, so nothing can be "
                           "imported this session: %2")
                            .arg(QDir::toNativeSeparators(m_path), m_readOnlyError));
        return std::nullopt;
    }
    if (path.isEmpty()) {
        setError(error, tr("Choose a mask library file to import."));
        return std::nullopt;
    }
    const QFileInfo source(path);
    if (!source.exists()) {
        setError(
            error,
            tr("The mask library file “%1” does not exist.").arg(QDir::toNativeSeparators(path)));
        return std::nullopt;
    }
    if (!source.isFile()) {
        setError(
            error,
            tr("The mask library path “%1” is not a file.").arg(QDir::toNativeSeparators(path)));
        return std::nullopt;
    }
    const QFileInfo target(m_path);
    if (sameFile(source, target)) {
        setError(error, tr("The mask library cannot be imported into itself."));
        return std::nullopt;
    }
    const UserMaskLibrary::LoadResult result = UserMaskLibrary::load(path, m_hashcatPath);
    if (result.status == StateFile::Status::Unreadable
        || result.status == StateFile::Status::Newer) {
        setError(error, result.error);
        return std::nullopt;
    }
    // Merge, never replace: the local entries stay, duplicate names are
    // renamed with a suffix.
    const UserMaskLibrary::MergeResult merged = UserMaskLibrary::merge(m_entries, result.entries);
    // Nothing merged: report without rewriting the store or taking a backup.
    if (merged.imported > 0 && !commit(merged.entries, error)) {
        return std::nullopt;
    }
    QStringList lines = result.notes;
    lines << (merged.imported == 1 ? tr("1 template imported.")
                                   : tr("%1 templates imported.").arg(merged.imported));
    lines << merged.renamed;
    return lines;
}

bool MaskLibraryStore::exportFile(const QString &path, QString *error) const
{
    if (m_readOnly) {
        setError(error, tr("The mask library file “%1” cannot be used, so nothing can be "
                           "exported this session: %2")
                            .arg(QDir::toNativeSeparators(m_path), m_readOnlyError));
        return false;
    }
    if (path.isEmpty()) {
        setError(error, tr("Choose a mask library file to export to."));
        return false;
    }
    if (sameFile(QFileInfo(path), QFileInfo(m_path))) {
        setError(error, tr("Choose a different file to export the library to."));
        return false;
    }
    return UserMaskLibrary::save(path, m_entries, error, m_hashcatPath);
}

bool MaskLibraryStore::commit(const QList<MaskLibrary::Template> &entries, QString *error)
{
    if (m_readOnly) {
        setError(error, m_note);
        return false;
    }
    if (m_lossy && m_backupPath.isEmpty()
        && !UserMaskLibrary::backup(m_path, &m_backupPath, error)) {
        return false;
    }
    QList<MaskLibrary::Template> normalized;
    normalized.reserve(entries.size());
    for (const MaskLibrary::Template &entry : entries) {
        normalized.append(normalizedEntry(entry));
    }
    if (!UserMaskLibrary::save(m_path, normalized, error, m_hashcatPath)) {
        return false;
    }
    m_entries = normalized;
    // The load notes described the replaced file and are stale from here on.
    m_note = m_lossy && !m_backupPath.isEmpty()
                 ? tr("The replaced mask library file was backed up to “%1”.")
                       .arg(QDir::toNativeSeparators(m_backupPath))
                 : QString();
    m_lossy = false;
    return true;
}
