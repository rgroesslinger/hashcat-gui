/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "attackmodeinfo.h"

const AttackModes::Info &AttackModes::of(AttackMode mode)
{
    for (const Info &info : Table) {
        if (info.mode == mode) {
            return info;
        }
    }
    static const Info unknown;
    return unknown;
}
