/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef FEEDSETTINGS_H
#define FEEDSETTINGS_H

#include "hashcatoptions.h"

#include <QLatin1StringView>
#include <QString>
#include <QStringList>

#include <array>
#include <cstdint>
#include <optional>
#include <span>

// The row-shaped settings of the feed modes. Cross-field rules stay in the
// validator; this table supplies the key, the HashcatOptions field, the value
// kind and the simple bounds.
namespace FeedSettings
{
enum class Kind : std::uint8_t { Number, U64, Decimal, Boolean, Text };

struct Spec {
    QLatin1StringView key;
    QString HashcatOptions::*target = nullptr;
    Kind kind = Kind::Text;
    qlonglong min = 0;
    qlonglong max = 0;
    double decimalMin = 0.0;
    double decimalMax = 0.0;
};

inline constexpr std::array Pcfg{
    Spec{AppConstants::HashcatSettings::Scale, &HashcatOptions::pcfgScale, Kind::Number, 1, 64},
    Spec{AppConstants::HashcatSettings::Costmax, &HashcatOptions::pcfgCostmax, Kind::Number, 1, 64},
    Spec{AppConstants::HashcatSettings::Weights, &HashcatOptions::pcfgWeights, Kind::Text},
    Spec{AppConstants::HashcatSettings::Threads, &HashcatOptions::pcfgThreads, Kind::Number, 0, 16},
    Spec{AppConstants::HashcatSettings::Kbits, &HashcatOptions::pcfgKbits, Kind::Number, 0, 27},
    Spec{AppConstants::HashcatSettings::Maxword, &HashcatOptions::pcfgMaxword, Kind::Text},
    Spec{AppConstants::HashcatSettings::Maxgain, &HashcatOptions::pcfgMaxgain, Kind::Decimal, 0, 0,
         1.0, 64.0},
    Spec{AppConstants::HashcatSettings::Walk, &HashcatOptions::pcfgWalk, Kind::Number, 0, 1},
    Spec{AppConstants::HashcatSettings::Mask, &HashcatOptions::pcfgMask, Kind::Text},
    Spec{AppConstants::HashcatSettings::Contains, &HashcatOptions::pcfgContains, Kind::Text},
};

inline constexpr std::array Prince{
    Spec{AppConstants::HashcatSettings::PwMin, &HashcatOptions::princePwMin, Kind::Number, 1, 32},
    Spec{AppConstants::HashcatSettings::PwMax, &HashcatOptions::princePwMax, Kind::Number, 1, 32},
    Spec{AppConstants::HashcatSettings::ElemCntMin, &HashcatOptions::princeElemCntMin, Kind::Number,
         1, 32},
    Spec{AppConstants::HashcatSettings::ElemCntMax, &HashcatOptions::princeElemCntMax, Kind::Number,
         0, 32},
    Spec{AppConstants::HashcatSettings::WlMax, &HashcatOptions::princeWlMax, Kind::U64},
    Spec{AppConstants::HashcatSettings::Kbits, &HashcatOptions::princeKbits, Kind::Number, 4, 31},
};

inline constexpr std::array Table{
    Spec{AppConstants::HashcatSettings::Identity, &HashcatOptions::tableIdentity, Kind::Boolean},
    Spec{AppConstants::HashcatSettings::Template, &HashcatOptions::tableTemplate, Kind::Boolean},
    Spec{AppConstants::HashcatSettings::Single, &HashcatOptions::tableSingle, Kind::Boolean},
    Spec{AppConstants::HashcatSettings::Cap, &HashcatOptions::tableCap, Kind::Number, 0,
         Q_INT64_C(0xffffffff)},
    Spec{AppConstants::HashcatSettings::Maxperm, &HashcatOptions::tableMaxperm, Kind::U64},
};

inline constexpr std::array TokenMask{
    Spec{AppConstants::HashcatSettings::PwMin, &HashcatOptions::tokenMaskPwMin, Kind::Number, 0,
         256},
    Spec{AppConstants::HashcatSettings::PwMax, &HashcatOptions::tokenMaskPwMax, Kind::Number, 0,
         256},
};

inline QString value(const HashcatOptions &options, const Spec &spec)
{
    return options.*spec.target;
}

// The first non-empty value whose kind or bounds are invalid, or nullptr.
const Spec *firstInvalid(const HashcatOptions &options, std::span<const Spec> specs);

// Whether one already-trimmed value satisfies the spec's kind and bounds.
bool validValue(const Spec &spec, const QString &text);

// The feed's accepted boolean spellings.
std::optional<bool> boolean(const QString &value);

// The keys of the non-empty fields, in table order.
QStringList typedKeys(const HashcatOptions &options, std::span<const Spec> specs);

// An "Extra settings" line is whitespace-separated; every reader splits it
// the same way.
QStringList splitSettings(const QString &text);

// One Token Mask cN= charset override.
struct CharsetOverride {
    QString token; // the original token, for messages
    QString value;
};

// The c1= through c8= overrides in already-split extra settings, by slot. A
// repeated cN= keeps the later token here; feed and launch validation refuse
// repeats. An empty value is still an override.
std::array<std::optional<CharsetOverride>, 8> charsetOverrides(const QStringList &settings);

// Applies Token Mask cN= overrides to already-resolved native charset values.
std::array<QString, 8> applyCharsetOverrides(std::array<QString, 8> charsets, bool tokenMask,
                                             const QStringList &settings);
// The effective checked charset values for options, with cN= overrides in Token Mask.
std::array<QString, 8> effectiveCharsets(const HashcatOptions &options);
} // namespace FeedSettings

#endif // FEEDSETTINGS_H
