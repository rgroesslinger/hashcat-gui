/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef USERMASKLIBRARY_H
#define USERMASKLIBRARY_H

#include "masklibrary.h"
#include "statefile.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

// The user's own mask templates: the library file next to the session, its
// validation, and the mapping to and from MaskLibrary::Template. UI
// independent, like MaskLibrary itself.
class UserMaskLibrary
{
    Q_DECLARE_TR_FUNCTIONS(UserMaskLibrary)

public:
    // Missing file: Status::Read with no entries - a fresh install is an
    // empty, writable library. A file that exists but cannot be used keeps
    // its status and error, and the caller must not write over it.
    struct LoadResult {
        StateFile::Status status = StateFile::Status::Unreadable;
        QList<MaskLibrary::Template> entries;
        QStringList notes;
        QString error;
        // True when loading dropped, repaired or upgraded stored content;
        // saving these entries would not write the file back unchanged.
        bool lossy = false;
    };

    static LoadResult load(const QString &path, const QString &resolvedHashcatPath);

    // Writes the whole list after validating every entry, creating the parent
    // directory first.
    static bool save(const QString &path, const QList<MaskLibrary::Template> &entries,
                     QString *errorMessage, const QString &resolvedHashcatPath = QString());

    // Copies path to a free sibling backup name (.bak, .bak.1, …), never
    // overwriting an existing backup. An absent file needs no backup and
    // succeeds with an empty backupPath; a failed copy returns false.
    static bool backup(const QString &path, QString *backupPath, QString *errorMessage);

    // A mask of ordinary (non-hex) semantics, every non-empty inline charset
    // expandable and sane increment bounds. File-valued charsets pass: their
    // bytes are unknown, not invalid.
    static bool validateEntry(const MaskLibrary::Template &entry, QString *error,
                              const QString &resolvedHashcatPath);

    // Appends imported entries to the local ones. A name that already exists
    // gets a " (2)" suffix instead of dropping the entry; the renamed lines are
    // ready to show. Names are the entries' identity.
    struct MergeResult {
        QList<MaskLibrary::Template> entries;
        int imported = 0;
        QStringList renamed;
    };
    static MergeResult merge(const QList<MaskLibrary::Template> &local,
                             const QList<MaskLibrary::Template> &imported);
};

// The library as one session works with it: the entries of one library file
// and the edits on them. Every edit is transactional - the entries change only
// once the file has been written - and a file that was repaired on load is
// backed up before it is first replaced.
class MaskLibraryStore
{
    Q_DECLARE_TR_FUNCTIONS(MaskLibraryStore)

public:
    MaskLibraryStore(QString path, QString resolvedHashcatPath);

    [[nodiscard]] const QList<MaskLibrary::Template> &entries() const
    {
        return m_entries;
    }
    // A newer or unreadable file is never written over.
    [[nodiscard]] bool isReadOnly() const
    {
        return m_readOnly;
    }
    // What the user should know about the file; empty when there is nothing.
    [[nodiscard]] QString note() const
    {
        return m_note;
    }

    // The hashcat program relative charset paths resolve against. It can
    // change in the settings while the store is alive.
    [[nodiscard]] QString hashcatPath() const
    {
        return m_hashcatPath;
    }
    void setHashcatPath(const QString &path)
    {
        m_hashcatPath = path;
    }

    // The edits return false and set error when nothing was changed; error may
    // be null. Names are the entries' identity, compared trimmed and
    // case-insensitively.
    bool add(const MaskLibrary::Template &entry, QString *error);
    // Replaces the entry stored under name; the name itself is kept.
    bool update(const QString &name, const MaskLibrary::Template &entry, QString *error);
    bool rename(const QString &name, const QString &newName, QString *error);
    bool remove(const QString &name, QString *error);

    // Merges another library file in. Returns the lines to report, or nullopt
    // with error set.
    std::optional<QStringList> importFile(const QString &path, QString *error);
    bool exportFile(const QString &path, QString *error) const;

private:
    [[nodiscard]] qsizetype indexOf(const QString &name) const;
    bool commit(const QList<MaskLibrary::Template> &entries, QString *error);

    QString m_path;
    QString m_hashcatPath;
    QList<MaskLibrary::Template> m_entries;
    QString m_note;
    QString m_readOnlyError;
    // Set once the lossy file has its backup, so a failed save does not make
    // another one on the next try.
    QString m_backupPath;
    bool m_readOnly = false;
    bool m_lossy = false;
};

#endif // USERMASKLIBRARY_H
