/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "pathmonitor.h"

#include "pathroles.h"
#include "programdirectory.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <algorithm>
#include <utility>

namespace
{
// hashcat's scan_directory() reads only non-hidden regular files, no recursion;
// a folder with none stops the feed. QDir::Hidden means different things on
// Unix and Windows, so include hidden entries and apply the dotfile rule
// ourselves.
bool hasWordlistFiles(const QString &path)
{
    const QDir folder(path);
    const QFileInfoList entries =
        folder.entryInfoList(QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot);
    return std::ranges::any_of(entries, [](const QFileInfo &info) {
        return !info.fileName().startsWith(QLatin1Char('.'));
    });
}
} // namespace

PathMonitor::PathMonitor(Kind kind, QObject *parent) : QObject(parent), m_kind(kind)
{
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
        recheck();
        // A directory that was renamed or removed loses its watch; add it
        // again if it is back under the same name.
        updateWatches();
    });
}

void PathMonitor::setPaths(const QStringList &paths)
{
    m_paths.clear();
    for (const QString &path : paths) {
        if (!path.isEmpty() && !m_paths.contains(path)) {
            m_paths << path;
        }
    }

    // Forget the old answers, so recheck() reports every path: the caller has
    // just built rows that have no state yet.
    m_available.clear();
    updateWatches();
    recheck();
}

bool PathMonitor::isAvailable(const QString &path) const
{
    return m_available.value(path, false);
}

bool PathMonitor::acceptsDroppedPath(const QString &path) const
{
    return m_kind != Kind::Table || !QFileInfo(path).isDir();
}

QString PathMonitor::resolvePath(const QString &path) const
{
    // Bundled ruleset names are hashcat's own lookup, not a filesystem path.
    if (m_kind == Kind::Pcfg && PathRoleRules::isBundledName(path)) {
        return path;
    }
    return ProgramPath::forHashcat(path, m_hashcatPath);
}

void PathMonitor::setHashcatPath(const QString &hashcatPath)
{
    if (m_hashcatPath == hashcatPath) {
        return;
    }
    m_hashcatPath = hashcatPath;
    // The rows keep their text; what they point at may have changed.
    updateWatches();
    recheck();
}

bool PathMonitor::isUsable(const QString &path) const
{
    // A bundled ruleset is a name hashcat resolves; do not stat the CWD.
    if (m_kind == Kind::Pcfg && PathRoleRules::isBundledName(path)) {
        return true;
    }
    const QFileInfo info(resolvePath(path));

    switch (m_kind) {
    case Kind::Wordlist:
        // Since hashcat 8.0.0 a folder is a base wordlist input; it has to hold
        // at least one file, because the feed skips subdirectories and dotfiles.
        return info.isFile() || (info.isDir() && hasWordlistFiles(info.filePath()));
    case Kind::Table:
        // The table feed opens every argument as a file; it never scans a
        // folder, so a folder is unusable whatever it contains.
        return info.isFile();
    case Kind::Pcfg:
        if (info.isFile()) {
            // A single archive is one of the two ruleset forms.
            return true;
        }
        if (info.isDir()) {
            // The other form: a folder named by its grammar.
            return QFileInfo(QDir(info.filePath()).filePath(QStringLiteral("Grammar/grammar.txt")))
                .isFile();
        }
        return PathRoleRules::isBundledName(path);
    }

    return false;
}

void PathMonitor::recheck()
{
    for (const QString &path : std::as_const(m_paths)) {
        const bool available = isUsable(path);
        if (m_available.contains(path) && m_available.value(path) == available) {
            continue;
        }

        m_available.insert(path, available);
        emit availabilityChanged(path, available);
    }
}

QStringList PathMonitor::watchDirectories(const QString &path) const
{
    if (m_kind == Kind::Pcfg && PathRoleRules::isBundledName(path)) {
        // hashcat's own lookup; there is no path to watch.
        return {};
    }

    const QString resolved = resolvePath(path);
    QStringList directories;

    // The parent is gone: watch the nearest existing ancestor, so that a
    // recreated directory produces an event and the next update can follow it
    // down again. The walk stops at the root - and at a drive or share that is
    // not available at all.
    QString directory = QFileInfo(resolved).absolutePath();
    while (!QFileInfo(directory).isDir()) {
        const QString parent = QFileInfo(directory).absolutePath();
        if (parent.isEmpty() || parent == directory) {
            directory.clear();
            break;
        }
        directory = parent;
    }
    if (!directory.isEmpty()) {
        directories << directory;
    }

    // The entries of a folder decide whether it is usable: an empty wordlist
    // folder becomes usable when a file arrives, and a ruleset folder becomes
    // usable when its grammar arrives. A table folder is unusable whatever is
    // inside it, so its parent is enough there.
    const QFileInfo info(resolved);
    if (info.isDir() && m_kind != Kind::Table) {
        const QString folder = info.absoluteFilePath();
        if (!directories.contains(folder)) {
            directories << folder;
        }
        if (m_kind == Kind::Pcfg) {
            // An existing Grammar/ can gain its grammar.txt without the ruleset
            // folder itself changing; a missing one arrives as an entry of the
            // folder watch above.
            const QString grammar = QDir(folder).filePath(QStringLiteral("Grammar"));
            if (QFileInfo(grammar).isDir() && !directories.contains(grammar)) {
                directories << grammar;
            }
        }
    }

    return directories;
}

void PathMonitor::updateWatches()
{
    QStringList directories;
    for (const QString &path : std::as_const(m_paths)) {
        const QStringList candidates = watchDirectories(path);
        for (const QString &directory : candidates) {
            if (!directories.contains(directory)) {
                directories << directory;
            }
        }
    }

    const QStringList watched = m_watcher.directories();
    for (const QString &directory : std::as_const(watched)) {
        if (!directories.contains(directory)) {
            m_watcher.removePath(directory);
        }
    }
    for (const QString &directory : std::as_const(directories)) {
        if (!watched.contains(directory)) {
            // A watch limit or a permission problem is not ours to fix, but a
            // silent failure would leave the list stale with no trace.
            if (!m_watcher.addPath(directory)) {
                qWarning().noquote()
                    << tr("Cannot watch the directory “%1”; its entries may stay stale.")
                           .arg(directory);
            }
        }
    }
}
