/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef LAUNCHVALIDATOR_H
#define LAUNCHVALIDATOR_H

#include "hashcatoptions.h"

#include <QString>
#include <QStringList>
#include <cstdint>

// What can keep the Execute button from starting anything, and the checks
// that find it before hashcat is started. The validator reads no settings:
// everything it needs is in the context, read on the calling thread.
namespace LaunchValidator
{
enum class LaunchError : std::uint8_t {
    None,
    NoHashFile,           // no hash file selected
    NoHashcatPath,        // the hashcat path was never configured
    HashcatPathMissing,   // configured, but the file is not there (anymore)
    HashcatNotExecutable, // configured, but it is not a file that can run
    NoTerminal,           // no terminal selected
    NoTerminals,          // this system has no supported terminal at all
    UnknownTerminal,      // the configured terminal is not installed
    NoWordlist,           // the mode reads word lists, none is selected
    MissingInput,         // a required input path does not exist
    WrongWordlistCount,   // the mode wants an exact number of word lists
    TooManyWordlists,     // more word lists than the mode accepts
    // The wordlist hashcat multiplies (?q) is read by one feed instance
    // from start to end, so unlike the base it cannot be a folder.
    WordlistMustBeFile,
    NoMask,           // the mode brute-forces a mask, none is given
    MaskTooLong,      // more positions than hashcat's mask processor holds
    InvalidMask,      // mask syntax or a custom charset reference is invalid
    InvalidCharset,   // inline custom charset expansion is invalid
    InvalidIncrement, // the increment bounds contradict each other or the mask
    // hashcat 8.0.0 silently ignores -i under --speed-only (it allows the
    // flag for ACT_CRACK | ACT_STDOUT | ACT_KEYSPACE), so refusing the
    // combination is a GUI policy: incrementing would make a fixed speed
    // measurement meaningless.
    IncrementWithSpeedOnly,
    RemoveInAssociation,             // hashcat refuses --remove in attack mode 9
    KeepGuessingWithRemove,          // hashcat refuses --keep-guessing with --remove
    NoTable,                         // the table feed got no table
    NoFeed,                          // the generic feed got no feed name
    MaskNeedsWordMarker,             // the mode 12 mask names no ?w word
    MaskMultipleWordMarkers,         // more than one ?w in the mask
    MaskQBeforeWord,                 // a ?q before the first ?w in the mask
    MaskMultipleQMarks,              // more than one ?q in the mask
    MaskQWithoutWordlist,            // ?q names a second word, no second wordlist
    SecondWordlistWithoutQ,          // two wordlists, no ?q for the second
    IncrementInMode12,               // hashcat refuses -i in the hybrid mode 12
    MaskMarkersNotAllowed,           // ?w/?q in a mode that rewrites them
    InvalidMaskFile,                 // a mask path is a folder or unreadable
    MaskFileNotAllowed,              // Token Mask does not read a mask file
    MaskFileWithCharset,             // a mask file and an emitted custom charset
    InvalidCharsetFile,              // a charset path is a folder or unreadable
    PcfgCharsetWithoutMask,          // a mode 4 charset has no mask= to sit in
    TooManyPcfgRulesets,             // more rulesets than the PCFG feed reads
    InvalidPcfgSetting,              // a mode 4 setting out of range or twice
    InvalidPrinceSetting,            // a mode 10 setting out of range or twice
    InvalidTokenMaskSetting,         // a mode 13 setting out of range or twice
    InvalidTableSetting,             // a mode 5 setting out of range or twice
    InvalidAssociationSetting,       // a mode 9 token that is not key=value
    AssociationSettingsWithWordlist, // settings only with no wordlist
    NoHashRecipe,                    // hash mode 4000 without its recipe
    InvalidOutfileFormat,            // --outfile-format is not 1..6 or a list of them
    InvalidOutfilePath,              // --outfile is a folder or has no usable parent
    InvalidCachePath,                // --cache-path is not an existing directory
    InvalidPotfilePath,              // --potfile-path is a directory or not writable
    InvalidSkip,                     // --skip is not an unsigned 128-bit number
    InvalidLimit,                    // --limit is not an unsigned 128-bit number or is 0
    InvalidOpenclDeviceTypes,        // -D is not a list of device types 1 and 2
    InvalidCpuAffinity,              // --cpu-affinity is not a list of CPU ids
    InvalidBackendDevices,           // --backend-devices is not a list of ids from 1
    InvalidSessionName,              // --session contains a path separator
    RulesFileMustBeFile,             // -r names a folder; hashcat reads files only
    InvalidPcfgRulesetPath,          // a mode 4 folder has no Grammar/grammar.txt
    InvalidTablePath,                // a table row names a folder
    PathCollision,                   // two launch roles resolve to the same path
    // A collected value holds NUL or a C0/DEL/C1 control other than tab.
    // A NUL would silently truncate the token at exec, so the launched command
    // would differ from the preview.
    InvalidCharacter,
};

// The roles a launch gives to a path. Used by the collision message to name
// both sides without the validator knowing any UI text.
enum class PathRole : std::uint8_t {
    None,
    HashFile,
    Outfile,
    Potfile,
    Wordlist,
    RulesFile,
    PcfgRuleset,
    Table,
    Cache,
    MaskFile,
    CharsetFile,
    // Not a role: one past the last value, so tables can be checked against
    // the enum at compile time.
    Count,
};

// Everything the validation reads. attackMode and hashFile live in options;
// there are no duplicate fields. hashcatPath is the stored value, used only
// for messages; resolvedHashcatPath is the absolute program the caller
// resolved from it, and the one the launch actually starts.
struct LaunchContext {
    QString hashcatPath;
    QString resolvedHashcatPath;
    QString configuredTerminal;
    QStringList availableTerminals;
    HashcatOptions options;
    // The launch checks input files; option-only callers can turn it off.
    bool checkInputExistence = true;
};

struct LaunchProblem {
    LaunchError code = LaunchError::None;
    // Display-only message or offending value, never parsed.
    QString detail;
    // 0-based charset row for charset errors, -1 otherwise.
    int charsetIndex = -1;
    // True when the offending charset came from a Token Mask cN= override.
    bool charsetFromOverride = false;
    // Set for PathCollision: the two roles that resolve to one path.
    PathRole firstRole = PathRole::None;
    PathRole secondRole = PathRole::None;

    [[nodiscard]] explicit operator bool() const
    {
        return code != LaunchError::None;
    }
};

// The option checks run first - they are what the user has just configured,
// and hashcat would only answer them with a usage error after the run has
// started - and the launch checks second. Within each group the order is
// part of the contract: the first problem found is the one reported.
LaunchProblem validate(const LaunchContext &context);
} // namespace LaunchValidator

#endif // LAUNCHVALIDATOR_H
