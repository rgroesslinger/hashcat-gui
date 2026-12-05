/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "hashcatenvironment.h"

#include "appconstants.h"
#include "executable.h"
#include "potfilequery.h"
#include "programdirectory.h"
#include "settingsmanager.h"

HashcatEnvironment::HashcatEnvironment(const QString &configuredPath)
    : m_configuredPath(configuredPath), m_resolvedPath(Executable::resolve(configuredPath))
{
    m_defaultPotfiles = PotfileQuery::defaultPotfileCandidates(m_resolvedPath);
}

HashcatEnvironment HashcatEnvironment::fromSettings()
{
    return HashcatEnvironment(
        SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath));
}

void HashcatEnvironment::reloadFromSettings()
{
    *this = fromSettings();
}

QString HashcatEnvironment::configuredPath() const
{
    return m_configuredPath;
}

QString HashcatEnvironment::resolvedPath() const
{
    return m_resolvedPath;
}

QStringList HashcatEnvironment::defaultPotfileCandidates() const
{
    return m_defaultPotfiles;
}

QString HashcatEnvironment::resolveDataPath(const QString &path) const
{
    return ProgramPath::forHashcat(path, m_resolvedPath);
}
