/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "launchmessage.h"

#include "appconstants.h"
#include "commandbuilder.h"
#include "pathroles.h"
#include "terminalcatalog.h"

#include <QCoreApplication>

namespace
{
#ifdef Q_OS_WIN
// A hand-typed path often lacks .exe; both path errors benefit from the note.
QString windowsSuffixNote()
{
    return QLatin1Char('\n')
           + QCoreApplication::translate(
               "LaunchMessage",
               "Windows executable names include their extension, for example hashcat.exe.");
}
#endif

} // namespace

// The texts are translated in the LaunchMessage context from the first
// extraction; the result is an aggregate, so Q_DECLARE_TR_FUNCTIONS cannot
// be used here.
LaunchMessage messageFor(const LaunchValidator::LaunchProblem &problem,
                         const LaunchValidator::LaunchContext &context,
                         const QString &fileMenuLabel, const QString &settingsMenuLabel)
{
    LaunchMessage message;

    // Messages that interpolate user input use Qt::PlainText: the default
    // AutoText would read a '<' in a path, value or token as markup.

    // No default case: a new LaunchError has to earn its message here.
    switch (problem.code) {
    case LaunchValidator::LaunchError::NoHashFile:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate("LaunchMessage", "Please choose a hash file.");
        break;

    case LaunchValidator::LaunchError::NoHashcatPath:
        message.icon = QMessageBox::Information;
        message.format = Qt::RichText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage",
                "Navigate to <b>%1 → %2</b> to configure the path to the hashcat executable.")
                .arg(fileMenuLabel, settingsMenuLabel);
        break;

    case LaunchValidator::LaunchError::HashcatPathMissing: {
        message.format = Qt::PlainText;
        QString text =
            QCoreApplication::translate("LaunchMessage",
                                        "The configured hashcat executable does not exist:\n%1\n"
                                        "Navigate to %2 → %3 to change it.")
                .arg(problem.detail, fileMenuLabel, settingsMenuLabel);
#ifdef Q_OS_WIN
        text += windowsSuffixNote();
#endif
        message.text = text;
        break;
    }

    case LaunchValidator::LaunchError::HashcatNotExecutable: {
        message.format = Qt::PlainText;
        QString text = QCoreApplication::translate(
                           "LaunchMessage", "The configured hashcat path is not an executable "
                                            "file:\n%1\n"
                                            "Navigate to %2 → %3 to change it.")
                           .arg(problem.detail, fileMenuLabel, settingsMenuLabel);
#ifdef Q_OS_WIN
        text += windowsSuffixNote();
#endif
        message.text = text;
        break;
    }

    case LaunchValidator::LaunchError::NoTerminal:
        message.icon = QMessageBox::Information;
        message.format = Qt::RichText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "Navigate to <b>%1 → %2</b> to select the terminal used for launching.")
                           .arg(fileMenuLabel, settingsMenuLabel);
        break;

    case LaunchValidator::LaunchError::NoTerminals:
        message.text = TerminalCatalog::noSupportedTerminalMessage();
        break;

    case LaunchValidator::LaunchError::UnknownTerminal:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage",
                "The configured terminal “%1” is not available. Available terminals: %2\n"
                "Navigate to %3 → %4 to change it.")
                .arg(context.configuredTerminal, problem.detail, fileMenuLabel, settingsMenuLabel);
        break;

    // The mode specific requirements. They are not misconfigurations of the
    // installation but of the attack itself, so the message says what the
    // mode needs instead of pointing at the settings.
    case LaunchValidator::LaunchError::NoWordlist:
        message.icon = QMessageBox::Information;
        message.text =
            QCoreApplication::translate("LaunchMessage", "This mode needs at least one wordlist.");
        break;

    case LaunchValidator::LaunchError::MissingInput:
        message.icon = QMessageBox::Warning;
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate("LaunchMessage", "The %1 does not exist:\n%2")
                           .arg(PathRoleRules::displayName(problem.firstRole), problem.detail);
        break;

    case LaunchValidator::LaunchError::WrongWordlistCount: {
        // WrongWordlistCount is only emitted for Combination (exactCount in
        // validateOptions), where min == max; other counts use NoWordlist or
        // TooManyWordlists.
        const CommandBuilder::ModeRequirements requirements =
            CommandBuilder::modeRequirements(context.options.attackMode);
        message.icon = QMessageBox::Information;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage",
                "This mode needs exactly %1 wordlists (left, right).\nCurrently selected: %2.")
                .arg(requirements.minWordlists)
                .arg(problem.detail);
        break;
    }

    case LaunchValidator::LaunchError::TooManyWordlists: {
        const CommandBuilder::ModeRequirements requirements =
            CommandBuilder::modeRequirements(context.options.attackMode);
        message.icon = QMessageBox::Information;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage",
                "Maximum number of wordlists for this mode: %1.\nCurrently selected: %2.")
                .arg(requirements.maxWordlists)
                .arg(problem.detail);
        if (context.options.attackMode == AttackMode::Association) {
            message.text +=
                QLatin1Char('\n')
                + QCoreApplication::translate(
                    "LaunchMessage", "hashcat pairs the two files by line here; this GUI offers "
                                     "only one wordlist for that role.");
        }
        break;
    }

    case LaunchValidator::LaunchError::WordlistMustBeFile:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "This wordlist has to be a file: hashcat reads it as a single list "
                           "(the ?q side, a feed’s wordlist, or the mode 7 wordlist of a run "
                           "without -O or rules), and a folder cannot be used there:\n%1")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::NoMask:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate("LaunchMessage", "This mode needs a mask.");
        break;

    case LaunchValidator::LaunchError::MaskTooLong:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "The mask has more than 256 positions; hashcat refuses it.");
        break;

    case LaunchValidator::LaunchError::InvalidMask:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate("LaunchMessage", "The mask is not valid:\n%1")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidCharset:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage", "A custom charset is not valid:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::NoTable:
        message.icon = QMessageBox::Information;
        message.text =
            QCoreApplication::translate("LaunchMessage", "This mode needs at least one table.");
        break;

    case LaunchValidator::LaunchError::NoFeed:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "This mode needs a feed: a bundled name (wordlist, stdin, random, …) "
                             "or the path of a feed file.");
        break;

    case LaunchValidator::LaunchError::MaskNeedsWordMarker:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "This mode pairs the wordlists with the mask; the mask needs a ?w "
                             "for the word.");
        break;

    case LaunchValidator::LaunchError::MaskMultipleWordMarkers:
        message.icon = QMessageBox::Information;
        message.text =
            QCoreApplication::translate("LaunchMessage", "The mask contains more than one ?w.");
        break;

    case LaunchValidator::LaunchError::MaskQBeforeWord:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate("LaunchMessage",
                                                   "The mask contains a ?q before the first ?w.");
        break;

    case LaunchValidator::LaunchError::MaskMultipleQMarks:
        message.icon = QMessageBox::Information;
        message.text =
            QCoreApplication::translate("LaunchMessage", "The mask contains more than one ?q.");
        break;

    case LaunchValidator::LaunchError::MaskQWithoutWordlist:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "The mask names a second word with ?q, but only one wordlist "
                             "is selected.");
        break;

    case LaunchValidator::LaunchError::SecondWordlistWithoutQ:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "Two wordlists are selected, but the mask has no ?q for the "
                             "second one.");
        break;

    case LaunchValidator::LaunchError::IncrementInMode12:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "The increment is not offered in this hybrid mode.");
        break;

    case LaunchValidator::LaunchError::MaskMarkersNotAllowed:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "The ?w and ?q markers are only offered in the hybrid mode "
                             "(mask + wordlists).");
        break;

    case LaunchValidator::LaunchError::InvalidMaskFile:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage", "The mask file has to be a readable file; hashcat reads its lines "
                                 "as masks:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::MaskFileNotAllowed:
        message.icon = QMessageBox::Information;
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage", "Token Mask does not read a mask file. Enter the mask itself, or "
                                 "choose another attack mode:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::MaskFileWithCharset:
        message.icon = QMessageBox::Information;
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage", "A mask file carries its own charsets on each line, so hashcat "
                                 "refuses it together with a custom charset. Clear the custom "
                                 "charsets, or use the mask itself:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidCharsetFile:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "The charset has to be a readable file or inline text; hashcat reads "
                           "an existing path as a charset file:\n%1")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::PcfgCharsetWithoutMask:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "A custom charset is used only inside a mask, and this run named no "
                             "mask. Add a mask= setting that references ?1–?8, for example "
                             "mask=?1?1?1?1, or a contains= setting such as contains=?1?d?d?d, or "
                             "clear the custom charset.");
        break;

    case LaunchValidator::LaunchError::TooManyPcfgRulesets:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "The PCFG feed reads at most %1 rulesets.\nCurrently selected: %2.")
                           .arg(AppConstants::Hashcat::MaxPcfgRulesets)
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidPcfgSetting:
    case LaunchValidator::LaunchError::InvalidPrinceSetting:
    case LaunchValidator::LaunchError::InvalidTokenMaskSetting:
    case LaunchValidator::LaunchError::InvalidTableSetting:
        message.icon = QMessageBox::Information;
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate("LaunchMessage",
                                                   "The setting “%1” is not valid for this mode.")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidAssociationSetting:
        message.icon = QMessageBox::Information;
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "The token “%1” is not a setting; settings are written as key=value.")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::AssociationSettingsWithWordlist:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "The settings line applies only while the words come from the hash "
                             "file. Clear either the settings line or the wordlist list.");
        break;

    case LaunchValidator::LaunchError::NoHashRecipe:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "The hash type 4000 describes its hashes as a recipe, for example\n"
                             "md5(md5(salt) . pass). Enter it in the hash recipe field.");
        break;

    case LaunchValidator::LaunchError::InvalidIncrement:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage",
            "The minimum increment length is larger than the maximum, or larger than the mask.");
        break;

    case LaunchValidator::LaunchError::InvalidOutfileFormat:
        message.format = Qt::PlainText;
        message.text = problem.detail.isEmpty()
                           ? QCoreApplication::translate("LaunchMessage",
                                                         "Enter an outfile format: one or more "
                                                         "comma-separated numbers from 1 to 6.")
                           : QCoreApplication::translate(
                                 "LaunchMessage",
                                 "The outfile format must be one or more comma-separated numbers "
                                 "from 1 to 6:\n%1")
                                 .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidOutfilePath:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage",
                                        "The outfile must be a writable file, or a new file in an "
                                        "existing writable folder:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidCachePath:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage", "The cache path must be an existing directory:\n%1")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidPotfilePath:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage", "The potfile path must be a writable file, or a new file in an "
                                 "existing writable folder:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidSkip:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage",
                                        "The skip value must be a whole number from 0 to %1:\n%2")
                .arg(QString(AppConstants::Validation::MaxUnsigned128), problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidLimit:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage",
                                        "The limit value must be a whole number from 1 to %1:\n%2")
                .arg(QString(AppConstants::Validation::MaxUnsigned128), problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidOpenclDeviceTypes:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "The device types must be 1 (CPU) or 2 (GPU), separated by commas:\n%1")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidCpuAffinity:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "The CPU affinity must be a comma-separated list of CPU numbers:\n%1")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidBackendDevices:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
                           "LaunchMessage",
                           "The backend devices must be a comma-separated list of device numbers "
                           "starting at 1:\n%1")
                           .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidSessionName:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage",
                                        "The session name must not contain a path separator:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::RulesFileMustBeFile:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage",
                                        "A rules file has to be a file; hashcat does not read a "
                                        "folder with -r:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidPcfgRulesetPath:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage",
                                        "A PCFG ruleset folder needs Grammar/grammar.txt; choose a "
                                        "ruleset file instead:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::InvalidTablePath:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage", "A table has to be a file; hashcat does not read a folder:\n%1")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::PathCollision:
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate("LaunchMessage",
                                        "The %1 and the %2 use the same path:\n%3\n"
                                        "hashcat writes one or both of them, so a run could change "
                                        "the file. Choose different paths.")
                .arg(PathRoleRules::displayName(problem.firstRole),
                     PathRoleRules::displayName(problem.secondRole), problem.detail);
        break;

    case LaunchValidator::LaunchError::IncrementWithSpeedOnly:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage", "The increment cannot be combined with the speed-only option.");
        break;

    case LaunchValidator::LaunchError::RemoveInAssociation:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage",
            "Removing cracked hashes is not possible in the association attack mode.");
        break;

    case LaunchValidator::LaunchError::KeepGuessingWithRemove:
        message.icon = QMessageBox::Information;
        message.text = QCoreApplication::translate(
            "LaunchMessage",
            "Keep guessing cannot be combined with removing cracked hashes from the hash file. "
            "Clear either option.");
        break;

    case LaunchValidator::LaunchError::InvalidCharacter:
        message.icon = QMessageBox::Information;
        message.format = Qt::PlainText;
        message.text =
            QCoreApplication::translate(
                "LaunchMessage", "This value contains a control character that cannot be passed to "
                                 "hashcat:\n%1\n"
                                 "Remove the character and try again.")
                .arg(problem.detail);
        break;

    case LaunchValidator::LaunchError::None:
        return {};
    }

    return message;
}

// A command the catalog refused to build. The two causes have one message
// each: an unknown terminal is a configuration problem, while a too-long
// command is the fixed CreateProcess limit of the encoded PowerShell script.
LaunchMessage messageFor(const LaunchCommand &command, const QString &configuredTerminal)
{
    LaunchMessage message;

    // No default case: a new refusal has to earn its message here.
    switch (command.refusal) {
    case LaunchCommand::Refusal::None:
        return {};

    case LaunchCommand::Refusal::UnknownTerminal:
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate("LaunchMessage",
                                                   "The configured terminal “%1” is not available.")
                           .arg(configuredTerminal);
        break;

    case LaunchCommand::Refusal::CommandTooLong:
        // The 12,000 is measured by tst_terminalcatalog; the script and the
        // CreateProcess margin are what set it.
        message.format = Qt::PlainText;
        message.text = QCoreApplication::translate(
            "LaunchMessage",
            "The command line is too long for a PowerShell terminal. The encoded script must fit "
            "into 32,767 characters, which leaves room for about 12,000 ASCII characters of "
            "hashcat arguments. Shorten the argument lists or their values and try again.");
        break;
    }

    return message;
}
