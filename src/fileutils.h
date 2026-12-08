/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef FILEUTILS_H
#define FILEUTILS_H

#include <QFile>
#include <QString>

// A free sibling name for a backup: "<path>.bak", then "<path>.bak.1",
// "<path>.bak.2", and so on. The file is never overwritten.
inline QString uniqueBackupPath(const QString &path)
{
    QString backup = path + QStringLiteral(".bak");
    for (int suffix = 1; QFile::exists(backup); ++suffix) {
        backup = path + QStringLiteral(".bak.%1").arg(suffix);
    }
    return backup;
}

#endif // FILEUTILS_H
