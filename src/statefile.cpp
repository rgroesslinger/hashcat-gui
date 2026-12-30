/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "statefile.h"

#include "appconstants.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace
{
// Reports a failure through errorMessage when the caller asked for it
void setError(QString *errorMessage, const QString &text)
{
    if (errorMessage) {
        *errorMessage = text;
    }
}
} // namespace

QString StateFile::sessionFilePath()
{
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dirPath).filePath(AppConstants::Files::SessionFile);
}

QString StateFile::maskLibraryFilePath()
{
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dirPath).filePath(AppConstants::Files::MaskLibraryFile);
}

StateFile::Document StateFile::readDocument(const QString &filename, QLatin1StringView section,
                                            int maxVersion)
{
    Document document;
    bool versionPresent = false;
    if (!read(filename, section, &document.values, &document.version, &document.otherSections,
              &document.error, &versionPresent)) {
        document.status = Status::Unreadable;
        return document;
    }
    // A section that explicitly names a negative version is malformed, not
    // the "no version at all" hand-edited file that reads as -1.
    if (versionPresent && document.version < 0) {
        document.status = Status::Unreadable;
        document.error = tr("The section names a version this build cannot understand.");
        return document;
    }
    if (document.version > maxVersion) {
        document.status = Status::Newer;
    } else if (document.version >= 0 && document.version < maxVersion) {
        document.status = Status::Older;
    } else {
        // The current version - or no version at all, which is applied like
        // an older file's values but without the note.
        document.status = Status::Read;
    }
    return document;
}

bool StateFile::write(const QString &filename, QLatin1StringView section, int version,
                      const QJsonObject &values, QString *errorMessage)
{
    QJsonObject sectionObject;
    sectionObject.insert(QStringLiteral("version"), version);
    sectionObject.insert(QStringLiteral("values"), values);

    QJsonObject sections;
    sections.insert(QString(section), sectionObject);

    QJsonObject root;
    root.insert(QStringLiteral("sections"), sections);

    // QSaveFile writes a temporary file and renames it on commit.
    QSaveFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(errorMessage,
                 tr("Could not open “%1” for writing: %2").arg(filename, file.errorString()));
        return false;
    }

    const QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(data) != data.size() || !file.commit()) {
        setError(errorMessage, tr("Could not write to “%1”: %2").arg(filename, file.errorString()));
        return false;
    }

    setError(errorMessage, QString());
    return true;
}

bool StateFile::read(const QString &filename, QLatin1StringView section, QJsonObject *values,
                     int *version, QStringList *otherSections, QString *errorMessage,
                     bool *versionPresent)
{
    if (values) {
        *values = QJsonObject();
    }
    if (version) {
        *version = -1;
    }
    if (otherSections) {
        otherSections->clear();
    }
    if (versionPresent) {
        *versionPresent = false;
    }

    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errorMessage,
                 tr("Could not open “%1” for reading: %2").arg(filename, file.errorString()));
        return false;
    }
    if (file.size() > AppConstants::Files::MaxStateFileBytes) {
        setError(errorMessage, tr("The file “%1” is too large to read.").arg(filename));
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        setError(errorMessage, tr("The file is not valid JSON: %1").arg(parseError.errorString()));
        return false;
    }

    // Valid JSON that is not an object - an array, a number, a string - has no
    // parse error to report, so it gets its own message.
    if (!document.isObject()) {
        setError(errorMessage, tr("The file does not contain a JSON object."));
        return false;
    }

    const QJsonObject root = document.object();
    if (!root.value(QStringLiteral("sections")).isObject()) {
        setError(errorMessage, tr("The file does not contain any sections."));
        return false;
    }

    const QJsonObject sections = root.value(QStringLiteral("sections")).toObject();

    // The sections the file holds besides the one that was asked for. They are
    // collected before the section is looked up, so that the message can name
    // them when the file holds something else.
    QStringList others;
    for (auto it = sections.constBegin(); it != sections.constEnd(); ++it) {
        if (it.key() != QString(section)) {
            others << it.key();
        }
    }
    if (otherSections) {
        *otherSections = others;
    }

    if (!sections.contains(QString(section))) {
        const QString message =
            others.isEmpty() ? tr("The file does not contain a “%1” section.").arg(QString(section))
                             : tr("The file does not contain a “%1” section; it holds %2.")
                                   .arg(QString(section), nameList(others));
        setError(errorMessage, message);
        return false;
    }

    const QJsonObject sectionObject = sections.value(QString(section)).toObject();
    if (!sectionObject.value(QStringLiteral("values")).isObject()) {
        setError(errorMessage,
                 tr("The “%1” section does not contain any values.").arg(QString(section)));
        return false;
    }

    const QJsonValue versionValue = sectionObject.value(QStringLiteral("version"));
    const bool hasVersion = sectionObject.contains(QStringLiteral("version"));
    if (hasVersion && !versionValue.isDouble()) {
        setError(
            errorMessage,
            tr("The “%1” section names a version that is not a number.").arg(QString(section)));
        return false;
    }
    if (values) {
        *values = sectionObject.value(QStringLiteral("values")).toObject();
    }
    if (versionPresent) {
        *versionPresent = hasVersion;
    }
    if (version) {
        *version = versionValue.toInt(-1);
    }

    setError(errorMessage, QString());
    return true;
}

QString StateFile::nameList(const QStringList &names, int limit)
{
    if (names.isEmpty()) {
        return {};
    }

    if (names.size() == 1) {
        return names.first();
    }
    limit = std::max(1, limit);

    if (names.size() <= limit) {
        return tr("%1 and %2")
            .arg(names.mid(0, names.size() - 1).join(QStringLiteral(", ")), names.last());
    }

    // More names than fit in a line: the first ones and the number of the
    // rest.
    return tr("%1 and %2 more")
        .arg(names.mid(0, limit).join(QStringLiteral(", ")), QString::number(names.size() - limit));
}

QString StateFile::unknownValuesNote(const QStringList &names)
{
    if (names.isEmpty()) {
        return {};
    }

    return tr("The file names values this version does not know, so they were not applied: %1.")
        .arg(nameList(names));
}

QString StateFile::wrongTypeValuesNote(const QStringList &names)
{
    if (names.isEmpty()) {
        return {};
    }

    return tr("The file holds values of the wrong type, so they were not applied: %1.")
        .arg(nameList(names));
}

QString StateFile::clampedValuesNote(const QStringList &names)
{
    if (names.isEmpty()) {
        return {};
    }

    return tr("The file holds numbers outside their allowed range, so they were clamped: %1.")
        .arg(nameList(names));
}

QString StateFile::unknownSelectionsNote(const QStringList &names)
{
    if (names.isEmpty()) {
        return {};
    }

    return tr("The file names selections this version does not offer, so the current selection "
              "was kept: %1.")
        .arg(nameList(names));
}

QStringList StateFile::versionNotes(int fileVersion, int currentVersion,
                                    const QStringList &otherSections)
{
    QStringList notes;

    // A newer format version is refused before it gets here: a name that
    // survived may mean something else there. A file that names no version
    // is hand-edited; its values are applied like an older file's.
    if (fileVersion >= 0 && fileVersion < currentVersion) {
        notes << tr("The file was made by an older version of hashcat-gui (format version %1; "
                    "this version reads format version %2).")
                     .arg(fileVersion)
                     .arg(currentVersion);
    }

    if (!otherSections.isEmpty()) {
        notes << tr("The file holds sections this import does not use: %1.")
                     .arg(nameList(otherSections));
    }

    return notes;
}

QString StateFile::newerVersionNote(int fileVersion, int currentVersion)
{
    return tr("The file is in format version %1, but this version reads format version %2, so it "
              "was not applied. Update hashcat-gui to read it.")
        .arg(fileVersion)
        .arg(currentVersion);
}
