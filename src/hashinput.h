/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef HASHINPUT_H
#define HASHINPUT_H

#include "programdirectory.h"

#include <QFileInfo>
#include <QString>
#include <cstdint>

// One hash field, resolved: an existing file is a path, everything else a
// literal hash. bcrypt and crypt hashes contain '/' and ':'.
struct HashInput {
    enum class Kind : std::uint8_t { Literal, File };

    Kind kind = Kind::Literal;
    // Exactly what the user entered.
    QString text;
    // The absolute path hashcat would read when kind is File.
    QString resolved;

    static HashInput resolve(const QString &entered, const QString &hashcatPath)
    {
        const QString resolved = ProgramPath::forHashcat(entered, hashcatPath);
        if (!entered.isEmpty() && QFileInfo(resolved).isFile()) {
            return {Kind::File, entered, resolved};
        }
        return {Kind::Literal, entered, resolved};
    }

    // A literal hash as one file-name component; a hash is not a path, so the
    // whole value survives instead of being cut at its last '/'.
    static QString safeName(const QString &value)
    {
        static const QString invalid = QStringLiteral("/\\<>:\"|?*");
        QString name = value;
        for (QChar &character : name) {
            const ushort code = character.unicode();
            if (invalid.contains(character) || code < 0x20 || code == 0x7f) {
                character = QLatin1Char('_');
            }
        }
        if (name.isEmpty() || name == QStringLiteral(".") || name == QStringLiteral("..")) {
            return QStringLiteral("hash");
        }
        return name.left(100);
    }
};

#endif // HASHINPUT_H
