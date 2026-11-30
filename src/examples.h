/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef EXAMPLES_H
#define EXAMPLES_H

#include "hashcatoptions.h"

#include <QLatin1StringView>
#include <array>

// The bundled example sessions, one per supported attack mode.
//
// The table lives here, not in appconstants.h, because AttackMode comes from
// hashcatoptions.h, which includes appconstants.h. Data files are resources,
// unpacked to the data directory before use: hashcat reads real paths.
namespace Examples
{
struct Entry {
    AttackMode attackMode = AttackMode::Straight;
    int hashType = 0;
    QLatin1StringView resource;
    QLatin1StringView password;
};

// Ordered like AllAttackModes and the attack mode combo.
inline constexpr auto All = std::to_array<Entry>({
    {AttackMode::Straight, 0, QLatin1StringView{":/sessions/example_straight.json"},
     QLatin1StringView{"Sunshine42!"}},
    {AttackMode::Combination, 100, QLatin1StringView{":/sessions/example_combination.json"},
     QLatin1StringView{"Winter2026!"}},
    {AttackMode::BruteForce, 1400, QLatin1StringView{":/sessions/example_bruteforce.json"},
     QLatin1StringView{"Nice!98"}},
    {AttackMode::Pcfg, 1700, QLatin1StringView{":/sessions/example_pcfg.json"},
     QLatin1StringView{"Meadow42!"}},
    {AttackMode::Table, 10, QLatin1StringView{":/sessions/example_table.json"},
     QLatin1StringView{"pl4n3t!"}},
    {AttackMode::HybridWordMask, 20, QLatin1StringView{":/sessions/example_hybrid_word_mask.json"},
     QLatin1StringView{"Dragon2026!"}},
    {AttackMode::HybridMaskWord, 500, QLatin1StringView{":/sessions/example_hybrid_mask_word.json"},
     QLatin1StringView{"87Autumn!"}},
    {AttackMode::Generic, 1000, QLatin1StringView{":/sessions/example_generic.json"},
     QLatin1StringView{"Copper27!"}},
    {AttackMode::Association, 1800, QLatin1StringView{":/sessions/example_association.json"},
     QLatin1StringView{"Harper"}},
    {AttackMode::Prince, 900, QLatin1StringView{":/sessions/example_prince.json"},
     QLatin1StringView{"sunflower"}},
    {AttackMode::Hybrid, 3200, QLatin1StringView{":/sessions/example_hybrid.json"},
     QLatin1StringView{"Coffee2Go!"}},
    {AttackMode::TokenMask, 1300, QLatin1StringView{":/sessions/example_tokenmask.json"},
     QLatin1StringView{"abcd"}},
});

// A path in a session file starts with this token; the loader replaces it
// with the native path of DataDirectory once the files are unpacked.
inline constexpr QLatin1StringView DataPrefix{"<examples>/"};
inline constexpr QLatin1StringView DataDirectory{"examples"};

inline constexpr auto DataFiles = std::to_array<QLatin1StringView>({
    QLatin1StringView{":/sessions/data/straight_words.txt"},
    QLatin1StringView{":/sessions/data/straight.rule"},
    QLatin1StringView{":/sessions/data/combination_left.txt"},
    QLatin1StringView{":/sessions/data/combination_right.txt"},
    QLatin1StringView{":/sessions/data/table_words.txt"},
    QLatin1StringView{":/sessions/data/substitutions.table"},
    QLatin1StringView{":/sessions/data/hybrid_word_mask_words.txt"},
    QLatin1StringView{":/sessions/data/hybrid_mask_word_words.txt"},
    QLatin1StringView{":/sessions/data/generic_words_a.txt"},
    QLatin1StringView{":/sessions/data/generic_words_b.txt"},
    QLatin1StringView{":/sessions/data/association.hash"},
    QLatin1StringView{":/sessions/data/hybrid_left.txt"},
    QLatin1StringView{":/sessions/data/hybrid_right.txt"},
    QLatin1StringView{":/sessions/data/prince_words.txt"},
    QLatin1StringView{":/sessions/data/tokenmask_tokens.txt"},
});
} // namespace Examples

#endif // EXAMPLES_H
