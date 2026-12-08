/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef HASHCATOPTIONS_H
#define HASHCATOPTIONS_H

#include "appconstants.h"

#include <QString>
#include <QStringList>
#include <array>
#include <cstdint>

// Supported attack modes, as numbered by hashcat (-a).
enum class AttackMode : std::uint8_t {
    Straight = 0,
    Combination = 1,
    BruteForce = 3,
    Pcfg = 4,
    Table = 5,
    HybridWordMask = 6,
    HybridMaskWord = 7,
    Generic = 8,
    Association = 9,
    Prince = 10,
    // The ?w/?q hybrid; 1, 6 and 7 are rewritten into it internally.
    Hybrid = 12,
    TokenMask = 13
};

// The attack modes in the order the combo box and the example menu show them.
inline constexpr auto AllAttackModes = std::to_array<AttackMode>({
    AttackMode::Straight,
    AttackMode::Combination,
    AttackMode::BruteForce,
    AttackMode::Pcfg,
    AttackMode::Table,
    AttackMode::HybridWordMask,
    AttackMode::HybridMaskWord,
    AttackMode::Generic,
    AttackMode::Association,
    AttackMode::Prince,
    AttackMode::Hybrid,
    AttackMode::TokenMask,
});

// One UI independent description of a hashcat invocation.
//
// MainWindow fills it from the widgets and CommandBuilder turns it into argv,
// so the argument rules are testable without a window and the gating stays in
// the builder. The member defaults are the widgets' start values.
struct HashcatOptions {
    bool useShortParameters = false;

    // -1 while no hash type is selected and -2 for the GUI's "Auto-detect"
    // entry: -m is left out for either, which is how hashcat autodetect is
    // requested. Never pass a negative value to hashcat.
    int hashType = -1;

    // --hash-recipe, the recipe of hash mode 4000. Emitted only for that
    // type, so a stale value a session carries never reaches the command.
    QString hashRecipe;

    AttackMode attackMode = AttackMode::Straight;

    bool remove = false;
    bool ignoreUsername = false;
    // --keep-guessing; hashcat refuses the pair with --remove.
    bool keepGuessing = false;

    // Files selected for -r, in list order. Only filled for attack modes
    // that accept rules.
    QStringList rulesFiles;
    // --rules-concat passes every rules file to hashcat in one run. Only
    // emitted together with the files it joins.
    bool rulesConcat = false;
    // Number of generated rules for -g, 0 means "do not pass -g"
    int generateRules = 0;

    // Mask of the mask based attack modes, empty means "no mask"
    QString mask;

    bool speedOnly = false;
    bool optimizedKernel = false;

    // Execution scheduling and output state, independent of the attack mode.
    QString session;
    int runtime = AppConstants::Defaults::Runtime; // seconds, 0 = no limit
    QString skip;
    QString limit;
    bool status = false;
    int statusTimer = AppConstants::Defaults::StatusTimer; // seconds
    bool force = false;
    bool potfileDisable = false;
    // --potfile-path; left out in mode 9 and under --potfile-disable, the
    // way JSON wins over the outfile format.
    QString potfilePath;

    // Mask incrementing, only meaningful in the mask based attack modes.
    bool increment = false;
    // -ii, right-to-left; only with incrementing, in short form instead of
    // -i (hashcat reads -ii as both).
    bool incrementInverse = false;
    int incrementMin = AppConstants::Defaults::IncrementMin; // 0 = hashcat default
    int incrementMax = AppConstants::Defaults::IncrementMax; // 0 = hashcat default

    // Wordlist interpretation, only meaningful in the wordlist modes.
    bool hexWordlist = false;
    QString encodingFrom;
    QString encodingTo;

    // Hardware selection and safety.
    QString openclDeviceTypes;
    bool hwmonTempAbort = false;
    int hwmonTempAbortCelsius = AppConstants::Defaults::HwmonTempAbort;

    // The single rules of the two wordlist sides (-j / -k). Which side exists
    // depends on the attack mode, see CommandBuilder::attackUsesRuleLeft() and
    // attackUsesRuleRight(); -r / -g are emitted for every mode that accepts
    // rules, see CommandBuilder::attackUsesRules().
    QString ruleLeft;
    QString ruleRight;

    struct Charset {
        bool enabled = false;
        QString value;
    };
    std::array<Charset, 4> customCharsets;

    bool hexCharset = false;
    bool hexSalt = false;

    // Passing an outfile is opt-in, not just a matter of the field being
    // filled: hashcat then writes to it behind the user's back.
    bool outfileEnabled = false;
    // The template as typed, with <unixtime> and <hash> still in it
    QString outfile;
    // Seconds since the epoch for <unixtime>, set once when the options are
    // collected. build() reads no clock, so a preview and a launch are
    // reproducible from the options they were built with.
    qint64 unixTime = 0;
    QString outfileFormat = AppConstants::Defaults::OutfileFormat;
    // --outfile-json wins over --outfile-format: the two are exclusive.
    bool outfileJson = false;
    // --cache-path, an existing directory hashcat keeps its cache in
    QString cachePath;

    QString cpuAffinity;
    QString backendDevices = AppConstants::Defaults::BackendDevices;

    QString hashFile;
    // True when hashFile holds a literal hash instead of a path. The caller
    // resolves it in hashcat's directory; the builder uses it for <hash>.
    bool hashInputIsLiteral = false;

    // The checked wordlists, in list order
    QStringList wordlists;

    // -a 4 (PCFG): the rulesets as positional arguments, then key=value
    // settings. Every value defaults to "not set" and stays out of the
    // command line; an empty ruleset list means the one bundled default.
    QStringList pcfgRulesets;
    QString pcfgScale;
    QString pcfgCostmax;
    QString pcfgWeights;
    QString pcfgThreads;
    QString pcfgKbits;
    QString pcfgMaxword;
    QString pcfgMaxgain;
    QString pcfgWalk;
    QString pcfgMask;
    // The fragments every candidate has to hold; mutually exclusive with mask.
    QString pcfgContains;
    // Settings the GUI has no field for, passed through as typed.
    QStringList pcfgExtraSettings;

    // -a 5 (table): the one wordlist (wordlists above), then the tables,
    // then key=value settings.
    QStringList tableFiles;
    QString tableIdentity;
    QString tableTemplate;
    QString tableSingle;
    QString tableCap;
    QString tableMaxperm;
    QStringList tableExtraSettings;

    // -a 10 (PRINCE): the one wordlist (wordlists above), then key=value
    // settings. Empty values stay out of the command line, so hashcat's own
    // defaults apply.
    QString princePwMin;
    QString princePwMax;
    QString princeElemCntMin;
    QString princeElemCntMax;
    QString princeWlMax;
    bool princeWlDistLen = false;
    QString princeKbits;
    QStringList princeExtraSettings;

    // -a 13 (token mask): the mask (mask above) and the token charsets
    // (customCharsets above), then key=value settings.
    QString tokenMaskPwMin;
    QString tokenMaskPwMax;
    QStringList tokenMaskExtraSettings;

    // -a 8 (generic feed): the feed name (a bundled name or a path) and its
    // positional arguments, in order. Their count is feed specific.
    QString feedName;
    QStringList feedArguments;

    // -a 9 (association): key=value settings, only in the form without a
    // wordlist - with one, hashcat reads the settings line as a path.
    QStringList associationSettings;
};

#endif // HASHCATOPTIONS_H
