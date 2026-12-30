/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef ATTACKMODEINFO_H
#define ATTACKMODEINFO_H

#include "hashcatoptions.h"

#include <array>
#include <cstddef>

// What one attack mode offers and reads. One row per enum value, in the same
// order as AllAttackModes; the compiler checks the two stay aligned.
namespace AttackModes
{
struct Info {
    AttackMode mode = AttackMode::Straight;
    bool usesMask = false;
    // A mask value may name a mask file. Token Mask parses the mask itself
    // and does not read one.
    bool usesMaskFile = false;
    bool usesIncrement = false;
    bool usesWordlists = false;
    // Rules apply in every mode since hashcat 8.0.0.
    bool usesRules = true;
    bool usesRuleLeft = false;
    bool usesRuleRight = false;
    bool usesCustomCharset = false;
    bool usesHexWordlist = false;
    bool usesWordlistEncoding = false;
    int minWordlists = 0;
    // -1 means "as many as the user selects".
    int maxWordlists = -1;
};

inline constexpr std::array<Info, 12> Table{{
    {.mode = AttackMode::Straight,
     .usesWordlists = true,
     .usesRuleLeft = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true,
     .minWordlists = 1},
    {.mode = AttackMode::Combination,
     .usesWordlists = true,
     .usesRuleLeft = true,
     .usesRuleRight = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true,
     .minWordlists = 2,
     .maxWordlists = 2},
    {.mode = AttackMode::BruteForce,
     .usesMask = true,
     .usesMaskFile = true,
     .usesIncrement = true,
     .usesCustomCharset = true},
    {.mode = AttackMode::Pcfg, .usesCustomCharset = true},
    {.mode = AttackMode::Table,
     .usesWordlists = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true,
     .minWordlists = 1,
     .maxWordlists = 1},
    {.mode = AttackMode::HybridWordMask,
     .usesMask = true,
     .usesMaskFile = true,
     .usesIncrement = true,
     .usesWordlists = true,
     .usesRuleLeft = true,
     .usesCustomCharset = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true,
     .minWordlists = 1},
    {.mode = AttackMode::HybridMaskWord,
     .usesMask = true,
     .usesMaskFile = true,
     .usesIncrement = true,
     .usesWordlists = true,
     .usesRuleRight = true,
     .usesCustomCharset = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true,
     .minWordlists = 1},
    {.mode = AttackMode::Generic,
     .usesRuleLeft = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true},
    {.mode = AttackMode::Association,
     .usesWordlists = true,
     .usesRuleLeft = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true,
     .maxWordlists = 1},
    {.mode = AttackMode::Prince, .usesWordlists = true, .minWordlists = 1, .maxWordlists = 1},
    {.mode = AttackMode::Hybrid,
     .usesMask = true,
     .usesMaskFile = true,
     .usesWordlists = true,
     .usesRuleLeft = true,
     .usesRuleRight = true,
     .usesCustomCharset = true,
     .usesHexWordlist = true,
     .usesWordlistEncoding = true,
     .minWordlists = 1,
     .maxWordlists = 2},
    {.mode = AttackMode::TokenMask,
     .usesMask = true,
     .usesIncrement = true,
     .usesCustomCharset = true},
}};

constexpr bool coversAllAttackModes()
{
    if (Table.size() != AllAttackModes.size()) {
        return false;
    }
    for (std::size_t i = 0; i < Table.size(); ++i) {
        if (Table.at(i).mode != AllAttackModes.at(i)) {
            return false;
        }
    }
    return true;
}
static_assert(coversAllAttackModes());

const Info &of(AttackMode mode);
} // namespace AttackModes

#endif // ATTACKMODEINFO_H
