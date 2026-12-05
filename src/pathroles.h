/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef PATHROLES_H
#define PATHROLES_H

#include "launchvalidator.h"

#include <QString>

// The display/role facts shared by the collision message, the path monitor
// and the launcher, plus the one canonicalization rule they must agree on.
namespace PathRoleRules
{
struct Rule {
    LaunchValidator::PathRole role = LaunchValidator::PathRole::None;
    const char *name = "";
    bool writes = false;
};

const Rule &of(LaunchValidator::PathRole role);
QString displayName(LaunchValidator::PathRole role);

// A bare ruleset name hashcat resolves itself, not a filesystem path.
bool isBundledName(const QString &path);

// Canonicalizes the nearest existing ancestor and appends the missing tail.
QString canonicalPath(const QString &path);
QString canonicalPath(const QString &path, const QString &hashcatPath);
} // namespace PathRoleRules

#endif // PATHROLES_H
