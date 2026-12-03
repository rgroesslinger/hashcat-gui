/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef HASHCATPARSEOPTIONS_H
#define HASHCATPARSEOPTIONS_H

#include "appconstants.h"

#include <QString>

// How hashcat reads a hash input: the mode plus the switches that change the
// parse. Shared by the launch options, the read-only potfile queries and
// Identify, so the three cannot drift apart.
struct HashcatParseOptions {
    int hashType = AppConstants::Hashcat::AutoDetectHashType;
    // --hash-recipe, emitted only for the recipe mode.
    QString hashRecipe;
    bool hexSalt = false;
    // The input carries a username prefix; the launch calls this --username.
    bool username = false;
};

#endif // HASHCATPARSEOPTIONS_H
