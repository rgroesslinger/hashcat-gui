/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "pathroles.h"

#include "programdirectory.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStringList>

#include <array>
#include <utility>

namespace
{
constexpr std::array<PathRoleRules::Rule, 8> RoleTable{{
    {LaunchValidator::PathRole::HashFile, QT_TRANSLATE_NOOP("LaunchMessage", "hash file"), false},
    {LaunchValidator::PathRole::Outfile, QT_TRANSLATE_NOOP("LaunchMessage", "outfile"), true},
    {LaunchValidator::PathRole::Potfile, QT_TRANSLATE_NOOP("LaunchMessage", "potfile"), true},
    {LaunchValidator::PathRole::Wordlist, QT_TRANSLATE_NOOP("LaunchMessage", "wordlist"), false},
    {LaunchValidator::PathRole::RulesFile, QT_TRANSLATE_NOOP("LaunchMessage", "rules file"), false},
    {LaunchValidator::PathRole::PcfgRuleset, QT_TRANSLATE_NOOP("LaunchMessage", "PCFG ruleset"),
     false},
    {LaunchValidator::PathRole::Table, QT_TRANSLATE_NOOP("LaunchMessage", "table"), false},
    {LaunchValidator::PathRole::Cache, QT_TRANSLATE_NOOP("LaunchMessage", "cache folder"), true},
}};
} // namespace

const PathRoleRules::Rule &PathRoleRules::of(LaunchValidator::PathRole role)
{
    for (const Rule &rule : RoleTable) {
        if (rule.role == role) {
            return rule;
        }
    }
    static const Rule none;
    return none;
}

QString PathRoleRules::displayName(LaunchValidator::PathRole role)
{
    const Rule &rule = of(role);
    return *rule.name == '\0' ? QString() : QCoreApplication::translate("LaunchMessage", rule.name);
}

bool PathRoleRules::isBundledName(const QString &path)
{
    return !path.contains(QLatin1Char('/')) && !path.contains(QLatin1Char('\\'))
           && !QDir::isAbsolutePath(path);
}

QString PathRoleRules::canonicalPath(const QString &path)
{
    if (path.isEmpty()) {
        return {};
    }

    QString existing = QFileInfo(path).absoluteFilePath();
    QStringList tail;
    while (!existing.isEmpty() && !QFileInfo::exists(existing)) {
        const QFileInfo info(existing);
        const QString name = info.fileName();
        if (name.isEmpty()) {
            break;
        }
        tail.prepend(name);
        const QString parent = info.absolutePath();
        if (parent == existing) {
            break;
        }
        existing = parent;
    }

    QString canonical = QFileInfo(existing).canonicalFilePath();
    if (canonical.isEmpty()) {
        canonical = existing;
    }
    for (const QString &name : std::as_const(tail)) {
        canonical = QDir(canonical).filePath(name);
    }
    return QDir::cleanPath(canonical);
}

QString PathRoleRules::canonicalPath(const QString &path, const QString &hashcatPath)
{
    return canonicalPath(ProgramPath::forHashcat(path, hashcatPath));
}
