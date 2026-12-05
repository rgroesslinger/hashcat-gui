/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef HASHCATENVIRONMENT_H
#define HASHCATENVIRONMENT_H

#include <QString>
#include <QStringList>

// The resolved hashcat program and the paths derived from it. Construct once
// from settings, reload after the settings change, and pass by value.
class HashcatEnvironment
{
public:
    explicit HashcatEnvironment(const QString &configuredPath = QString());

    [[nodiscard]] static HashcatEnvironment fromSettings();
    void reloadFromSettings();

    [[nodiscard]] QString configuredPath() const;
    [[nodiscard]] QString resolvedPath() const;
    [[nodiscard]] QStringList defaultPotfileCandidates() const;
    // A data path relative to the hashcat directory, like hashcat reads it.
    [[nodiscard]] QString resolveDataPath(const QString &path) const;

private:
    QString m_configuredPath;
    QString m_resolvedPath;
    QStringList m_defaultPotfiles;
};

#endif // HASHCATENVIRONMENT_H
