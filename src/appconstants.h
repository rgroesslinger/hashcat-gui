/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef APPCONSTANTS_H
#define APPCONSTANTS_H

#include <QLatin1StringView>
#include <QString>
#include <QtGlobal>
#include <array>
#include <type_traits>

// Application wide constants.
//
// Protocol tokens are QLatin1StringView (ASCII, allocation free). User-visible
// text that may be non-ASCII stays UTF-8 and is converted with
// QString::fromUtf8().
namespace AppConstants
{

// The languages the settings dialog offers.
// What gets stored is always the locale code, never the display text, so
// relabeling an entry cannot orphan a saved setting. Both members hold UTF-8
// and are converted with QString::fromUtf8() where they are shown.
namespace Languages
{
struct Language {
    const char *code;
    const char *name;
};
// Sorted alphabetically by language code (ISO 639-1, with region suffix).
// Keep this order when adding new languages.
inline constexpr auto Available = std::to_array<Language>({
    {"de", "Deutsch"},
    {"en", "English"},
    {"es", "Español"},
    {"fr", "Français"},
    {"it", "Italiano"},
    {"ja", "日本語"},
    {"ko", "한국어"},
    {"pl", "Polski"},
    {"pt_BR", "Português (Brasil)"},
    {"ru", "Русский"},
    {"sr", "Srpski"},
    {"tr", "Türkçe"},
    {"uk", "Українська"},
    {"zh_CN", "简体中文"},
    {"zh_TW", "繁體中文"},
});
// What a fresh install gets before anything was ever saved, and what the
// dialog falls back to when the key holds a code that is no longer offered:
// System default - follow the environment's locale, which lands on English
// whenever no catalog answers for it.
inline constexpr const char *Default = "";
} // namespace Languages

// Keys passed to SettingsManager. SettingsManager takes plain strings, so a
// mistyped key does not fail - it simply stores the value somewhere else.
namespace SettingsKeys
{
inline constexpr QLatin1StringView HashcatPath{"hashcatPath"};
inline constexpr QLatin1StringView Terminal{"terminal"};
inline constexpr QLatin1StringView UseShortParameters{"useShortParameters"};
// Whether the terminal prints the command hashcat receives before it starts.
inline constexpr QLatin1StringView ShowLaunchCommand{"showLaunchCommand"};
// Whether the application restores the last session at the next start.
inline constexpr QLatin1StringView RestoreSession{"restoreSession"};
// The color scheme the user chose, see the Appearance namespace below.
inline constexpr QLatin1StringView ColorScheme{"colorScheme"};
// Locale code of the UI language, see the Languages namespace above.
inline constexpr QLatin1StringView Language{"language"};

// The type of value a stored setting takes. The import checks a value against
// the type of its key before it applies it.
enum class Type : quint8 {
    String,
    Boolean,
};

struct Entry {
    QLatin1StringView key;
    Type type = Type::String;
    // What the setting starts with: the text for a string setting, the
    // switch for a boolean one. The text is UTF-8, as everywhere else in the
    // application.
    const char *textDefault = "";
    bool boolDefault = false;
};

// Every key the settings are made of, with the type of value it takes and the
// value it starts with. The export and the import both read this table, so a
// new setting is one entry here; the tests then say what else is missing.
inline constexpr auto All = std::to_array<Entry>({
    {HashcatPath, Type::String, "", false},
    {Terminal, Type::String, "", false},
    {UseShortParameters, Type::Boolean, "", false},
    {ShowLaunchCommand, Type::Boolean, "", false},
    {RestoreSession, Type::Boolean, "", true},
    {ColorScheme, Type::String, "", false},
    {Language, Type::String, Languages::Default, false},
});

// The default of a setting, in the type the setting takes.
template <typename T> T defaultOf(QLatin1StringView key)
{
    for (const Entry &entry : All) {
        if (entry.key != key) {
            continue;
        }
        if constexpr (std::is_same_v<T, bool>) {
            return entry.boolDefault;
        } else {
            return QString::fromUtf8(entry.textDefault);
        }
    }
    return T();
}
} // namespace SettingsKeys

// The version of the settings a file holds.
//
// The widget names of the session and the keys of the settings change
// independently of each other, so each of them has its own version.
namespace Settings
{
inline constexpr int Version = 1;
} // namespace Settings

// The names of the sections a file can hold.
//
// They are constants and not the name of a class: the section of the session
// used to be keyed by the class name, so renaming that class would orphan
// every session that was ever written.
namespace FileSections
{
inline constexpr QLatin1StringView Session{"session"};
inline constexpr QLatin1StringView Settings{"settings"};
inline constexpr QLatin1StringView MaskLibrary{"masklibrary"};
} // namespace FileSections

// The user's mask library: entries the mask library dialog saves, kept in
// the same envelope as the session.
namespace MaskLibrary
{
inline constexpr int Version = 1;
} // namespace MaskLibrary

// The color schemes the settings dialog offers.
//
// The empty scheme is the system default: the desktop decides, and the
// application keeps out of it. The other two are the values that get stored.
namespace Appearance
{
inline constexpr QLatin1StringView ColorSchemeLight{"light"};
inline constexpr QLatin1StringView ColorSchemeDark{"dark"};
} // namespace Appearance

namespace Files
{
// Saved by MainWindow::saveSession(), relative to
// QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
inline constexpr QLatin1StringView SessionFile{"session.json"};
// Appended to the session path when the stored file cannot be used: the run
// is kept next to it instead of being dropped.
inline constexpr QLatin1StringView SessionRecoverySuffix{".recovered"};
// Suggested names for the files the File menu exports.
inline constexpr QLatin1StringView SessionExport{"hashcat-gui-session.json"};
inline constexpr QLatin1StringView SettingsExport{"hashcat-gui-settings.json"};
// The mask library between two runs, and the name an export suggests.
inline constexpr QLatin1StringView MaskLibraryFile{"mask-library.json"};
inline constexpr QLatin1StringView MaskLibraryExport{"hashcat-gui-mask-library.json"};
// Mask and charset file extensions shown in the pickers.
inline constexpr QLatin1StringView MaskFileSuffix{"hcmask"};
inline constexpr QLatin1StringView CharsetFileSuffix{"hcchr"};
// Hashcat's Token Mask token-set file extension (tokensets/*.tokenset).
inline constexpr QLatin1StringView TokenSetFileSuffix{"tokenset"};
// The command preview: it is regenerated on every change, so it must never
// be part of a stored session.
inline constexpr QLatin1StringView PreviewWidget{"lineEdit_command"};
// A session or settings file larger than this is refused unparsed.
inline constexpr qint64 MaxStateFileBytes = Q_INT64_C(8) * 1024 * 1024;
// The folder windeployqt writes the combined Qt catalogs into.
inline constexpr QLatin1StringView QtTranslationsDirectory{"translations"};
} // namespace Files

// The session format: widgets are stored by object name, so a name is part of
// it. An older file is applied and its unusable values are named; a newer one
// is refused, because a surviving name may mean something else there. A
// removed widget does not bump the version: its name goes to
// RetiredWidgetNames (never reused), so old sessions load without a warning.
namespace Sessions
{
inline constexpr int Version = 1;

// The object names of widgets that were removed. Their values cannot be
// applied, and reporting them would hit every session written before the
// removal - not a hand edit or a file of another version.
inline constexpr auto RetiredWidgetNames = std::to_array<QLatin1StringView>({
    QLatin1StringView{"checkBox_override_workload_profile"},
    QLatin1StringView{"comboBox_workload_profile"},
    QLatin1StringView{"spinBox_segment_size"},
});
} // namespace Sessions

// Values the widgets start with. The identical defaults are baked into the
// .ui files (lineEdit_outfile_format = "1,2", lineEdit_backend_devices is empty),
// so these constants only describe what code constructing the widgets itself
// gets.
namespace Defaults
{
inline constexpr QLatin1StringView OutfileFormat{"1,2"};
// Empty means "let hashcat use every backend device". Hashcat device ids
// start at 1, so there is no valid zero value to store here.
inline constexpr QLatin1StringView BackendDevices{};
inline constexpr QLatin1StringView OutfileSuffix{".out"};
inline constexpr int Runtime = 0;         // seconds, 0 = unlimited
inline constexpr int StatusTimer = 10;    // seconds, hashcat's own default
inline constexpr int HwmonTempAbort = 90; // degrees Celsius
inline constexpr int IncrementMin = 0;    // 0 = hashcat default
inline constexpr int IncrementMax = 0;    // 0 = hashcat default
// spinBox_generate_rules has no value property in the .ui file: its effective
// default is its minimum, and the reset writes the same number.
inline constexpr int GenerateRules = 1;
} // namespace Defaults

// The pattern the keyspace bounds -s and -l have to match. Hashcat takes them
// as plain unsigned numbers, and they reach far beyond what a spin box can
// hold, so the two fields filter on this pattern instead of on a numeric
// validator.
namespace Validation
{
inline constexpr QLatin1StringView Digits{R"(\A[0-9]*\z)"};
// -D takes a number list of the device types 1 (CPU) and 2 (GPU); 3, the
// accelerators, is gone with hashcat 8.0.0. Spaces around the numbers are
// fine, as in hashcat's own number list.
inline constexpr QLatin1StringView DeviceTypes{R"(\A\s*([12]\s*(,\s*[12]\s*)*)?\z)"};
// The largest value hc_strtou128() accepts.
inline constexpr QLatin1StringView MaxUnsigned128{"340282366920938463463374607431768211455"};
// The shapes the feeds of the attack modes 4 and 5 parse themselves and a
// plain integer validator cannot hold: the colon separated weights list,
// maxword's multiple of 16, the dot separated decimal and the boolean flags.
// weights: the feed parses each share with strtod(), so a fraction or an
// exponent is a number too; inf/nan and hex floats stay out deliberately.
inline constexpr QLatin1StringView WeightsList{
    R"(\A[0-9]+([.][0-9]+)?([eE][+-]?[0-9]+)?(:[0-9]+([.][0-9]+)?([eE][+-]?[0-9]+)?)*\z)"};
inline constexpr QLatin1StringView MaxwordValue{R"(\A(0|16|32)?\z)"};
inline constexpr QLatin1StringView DecimalNumber{R"(\A[0-9]+([.][0-9]+)?\z)"};
// The table flags: the feed reads them as booleans and takes exactly these
// spellings, case-sensitive (feed_param_store); empty is its default.
inline constexpr QLatin1StringView BinaryFlag{R"(\A([01]|yes|no|true|false|on|off)?\z)"};
// --outfile-format: one or more comma-separated format numbers from 1 to 6.
// Empty is not valid: hashcat answers --outfile-format '' with an error.
inline constexpr QLatin1StringView OutfileFormatList{R"(\A[1-6](,[1-6])*\z)"};
// --cpu-affinity: hashcat reads a comma-separated list of CPU ids; 0 clears
// the affinity mask (its own convention for "no pinning").
inline constexpr QLatin1StringView CpuAffinityList{R"(\A\s*[0-9]+\s*(,\s*[0-9]+\s*)*\z)"};
// --backend-devices: device ids start at 1; hashcat refuses 0.
inline constexpr QLatin1StringView BackendDeviceList{
    R"(\A\s*[1-9][0-9]*\s*(,\s*[1-9][0-9]*\s*)*\z)"};
// --session: hashcat writes <session>.pid/.log/.restore beside its working
// directory, so a separator would take those files somewhere else.
inline constexpr QLatin1StringView SessionName{R"(\A[^/\\]*\z)"};
// The shape upstream calls a setting (feed_param_is_setting(), deliberately
// shape based: a misspelled key has to be reported as an unknown setting, not
// as a filename). A mode 9 token that fails this shape would be read as a
// wordlist instead, silently or with a path error naming the setting.
inline constexpr QLatin1StringView AssociationSetting{R"(\A[A-Za-z][A-Za-z0-9._-]*=)"};
} // namespace Validation

// The positional settings of the feed modes (-a 4, -a 5) and of the
// association attack, written as key=value after the positional inputs.
// Protocol tokens, so they are never translated.
namespace HashcatSettings
{
inline constexpr QLatin1StringView Scale{"scale"};
inline constexpr QLatin1StringView Costmax{"costmax"};
inline constexpr QLatin1StringView Weights{"weights"};
inline constexpr QLatin1StringView Threads{"threads"};
inline constexpr QLatin1StringView Kbits{"kbits"};
inline constexpr QLatin1StringView Maxword{"maxword"};
inline constexpr QLatin1StringView Maxgain{"maxgain"};
inline constexpr QLatin1StringView Walk{"walk"};
inline constexpr QLatin1StringView Mask{"mask"};
inline constexpr QLatin1StringView Omen{"omen"};
inline constexpr QLatin1StringView Hintaccount{"hintaccount"};
inline constexpr QLatin1StringView Hintwords{"hintwords"};
inline constexpr QLatin1StringView Hintfile{"hintfile"};
// The candidate window and word count of the PRINCE and token mask feeds.
inline constexpr QLatin1StringView PwMin{"pw-min"};
inline constexpr QLatin1StringView PwMax{"pw-max"};
inline constexpr QLatin1StringView ElemCntMin{"elem-cnt-min"};
inline constexpr QLatin1StringView ElemCntMax{"elem-cnt-max"};
inline constexpr QLatin1StringView WlMax{"wl-max"};
inline constexpr QLatin1StringView WlDistLen{"wl-dist-len"};
// The PCFG filter that keeps candidates holding a set of fragments.
inline constexpr QLatin1StringView Contains{"contains"};
inline constexpr QLatin1StringView Identity{"identity"};
inline constexpr QLatin1StringView Template{"template"};
inline constexpr QLatin1StringView Single{"single"};
inline constexpr QLatin1StringView Cap{"cap"};
inline constexpr QLatin1StringView Maxperm{"maxperm"};
} // namespace HashcatSettings

// Placeholders the user can type into the outfile field.
namespace Placeholders
{
inline constexpr QLatin1StringView UnixTime{"<unixtime>"};
inline constexpr QLatin1StringView Hash{"<hash>"};
} // namespace Placeholders

// Fixed reference tables for the help tooltips. Hashcat syntax, so they are
// non-translatable constants here. UTF-8 rather than Latin-1: the charset
// table carries typographic punctuation, so the caller converts it where it
// shows it.
namespace HelpText
{
inline constexpr const char *OutfileFormats = "  1 = hash[:salt]\n"
                                              "  2 = plain\n"
                                              "  3 = hex_plain\n"
                                              "  4 = crack_pos\n"
                                              "  5 = timestamp absolute\n"
                                              "  6 = timestamp relative";
inline constexpr const char *OpenClDeviceTypes = "  1 = CPU\n"
                                                 "  2 = GPU\n"
                                                 "  Separate multiple values with commas.";
inline constexpr const char *CommonEncodings = "  utf-8, utf-16le, utf-16be,\n"
                                               "  iso-8859-1, iso-8859-15, windows-1252";
} // namespace HelpText

// Fixed external links. Only the label around a link is translatable.
namespace Urls
{
inline constexpr QLatin1StringView Hashcat{"https://hashcat.net"};
inline constexpr QLatin1StringView HashcatFaq{
    "https://hashcat.net/wiki/doku.php?id=frequently_asked_questions"};
inline constexpr QLatin1StringView Project{"https://github.com/rgroesslinger/hashcat-gui"};
inline constexpr QLatin1StringView Issues{"https://github.com/rgroesslinger/hashcat-gui/issues"};
// The mask attack documentation the mask library links to.
inline constexpr QLatin1StringView HashcatMaskAttack{
    "https://hashcat.net/wiki/doku.php?id=mask_attack"};
// The latest release as the GitHub API reports it, and the page a user can
// open to read about it.
inline constexpr QLatin1StringView LatestReleaseApi{
    "https://api.github.com/repos/rgroesslinger/hashcat-gui/releases/latest"};
inline constexpr QLatin1StringView LatestReleasePage{
    "https://github.com/rgroesslinger/hashcat-gui/releases/latest"};
// The license of the application.
inline constexpr QLatin1StringView License{
    "https://github.com/rgroesslinger/hashcat-gui/blob/master/LICENSE"};
// The FAQ entry that explains the slow hash type query on Windows. The anchor
// is the heading in FAQ.yaml; changing that heading breaks this link.
inline constexpr QLatin1StringView FaqHashTypesTimeout{
    "https://github.com/rgroesslinger/hashcat-gui/blob/master/FAQ.md"
    "#why-does-loading-the-hash-types-take-so-long-on-windows"};
} // namespace Urls

// How the About dialog asks GitHub for a newer release.
namespace UpdateCheck
{
// A request that hangs must not keep the dialog busy forever.
inline constexpr int RequestTimeoutMs = 10000;
// A release answer is one small JSON object; a larger body is not one and is
// refused unparsed rather than read into memory.
inline constexpr qint64 MaxResponseBytes = qint64{1024} * 1024;
} // namespace UpdateCheck

// Presentation constants shared by the window, the shortcuts dialog and the
// command preview.
namespace Presentation
{
// The order of the groups in the shortcuts dialog.
inline constexpr int ShortcutGroupNavigation = 1;
inline constexpr int ShortcutGroupCommandBar = 2;
inline constexpr int ShortcutGroupLists = 3;
inline constexpr int ShortcutGroupOther = 4;
// The width at which the command tooltip starts a new line.
inline constexpr int CommandPreviewWrapColumns = 120;
// Room for the window decorations when capping a window to the screen.
inline constexpr int ScreenMarginWidth = 40;
inline constexpr int ScreenMarginHeight = 80;
} // namespace Presentation

// The terminal launch command's limits.
namespace Terminal
{
// CreateProcessW refuses a command line longer than 32,767 characters. The
// same limit is applied on every platform, so a refusal does not depend on
// the OS.
inline constexpr int MaxCommandLineChars = 32767;
// The margin covers the program name, its quotes and the fixed flags.
inline constexpr int CommandLineMargin = 64;
} // namespace Terminal

// Command line tokens that belong to hashcat itself.
namespace Hashcat
{
// The executable names looked up on PATH when no path is configured. The
// Windows build ships hashcat.exe. On Unix, make install and the distribution
// packages install "hashcat"; only the release archive ships "hashcat.bin".
// The installed name is probed first: a setup that has both is a wrapper or a
// symlink around the same binary.
#ifdef Q_OS_WIN
inline constexpr auto ExecutableNames = std::to_array<QLatin1StringView>({
    QLatin1StringView{"hashcat.exe"},
});
#else
inline constexpr auto ExecutableNames = std::to_array<QLatin1StringView>({
    QLatin1StringView{"hashcat"},
    QLatin1StringView{"hashcat.bin"},
});
#endif
inline constexpr QLatin1StringView Quiet{"--quiet"};
inline constexpr QLatin1StringView ExampleHashes{"--example-hashes"};
inline constexpr QLatin1StringView MachineReadable{"--machine-readable"};
inline constexpr QLatin1StringView Version{"--version"};
// The hashcat release the version check compares against; older builds may
// still work.
inline constexpr QLatin1StringView MinimumVersion{"8.1.0"};
// Typing a path must not start one --version process per keystroke.
inline constexpr int VersionProbeDebounceMs = 250;
inline constexpr QLatin1StringView Identify{"--identify"};
inline constexpr QLatin1StringView BackendInfo{"--backend-info"};
inline constexpr QLatin1StringView Show{"--show"};
inline constexpr QLatin1StringView Left{"--left"};
inline constexpr QLatin1StringView LogfileDisable{"--logfile-disable"};
inline constexpr QLatin1StringView Json{"--json"};
inline constexpr QLatin1StringView Username{"--username"};
inline constexpr QLatin1StringView HexSalt{"--hex-salt"};
inline constexpr QLatin1StringView PotfilePath{"--potfile-path"};
inline constexpr QLatin1StringView HashTypeShort{"-m"};
inline constexpr QLatin1StringView PotfileSessionPrefix{"hcgui-pot-"};
inline constexpr QLatin1StringView IdentifySessionPrefix{"hcgui-id-"};
inline constexpr QLatin1StringView HashTypeSessionPrefix{"hcgui-type-"};
inline constexpr QLatin1StringView BackendInfoSessionPrefix{"hcgui-backend-"};
// Silences the deprecated-mode notice on stdout; no other effect on --show/--left.
inline constexpr QLatin1StringView DeprecatedCheckDisable{"--deprecated-check-disable"};
// The show parser retains at most this many entries; the counts stay complete.
inline constexpr int PotfileMaxEntries = 100000;
// A potfile line longer than this is skipped as malformed instead of being
// read whole into memory. hashcat caps its own lines at 16 MiB.
inline constexpr qint64 PotfileMaxLineBytes = qint64{1024} * 1024;
// The duplicate detector remembers at most this many distinct lines. A larger
// file keeps exact totals, but the duplicate count becomes a lower bound.
inline constexpr int PotfileMaxFingerprints = 1000000;
// Above this many rows, typed search text filters on a short timer instead of
// re-scanning the whole table on every keystroke. Small tables stay immediate.
inline constexpr int PotfileFilterDebounceThreshold = 5000;
inline constexpr int PotfileFilterDebounceMs = 150;
// Failure dialogs keep the useful part of a hashcat error without copying a
// whole --show reply into the widget.
inline constexpr int PotfileDiagnosticLimitChars = 16 * 1024;
// Typed text settles for this long before the command preview rebuilds.
inline constexpr int CommandPreviewDebounceMs = 50;
// A value starting with '-' would be read as an option, not as the hash to identify.
inline constexpr QLatin1StringView OptionTerminator{"--"};
// Backend init can be slow on a fresh driver; queries that need it get longer.
inline constexpr int BackendInfoTimeoutMs = 60000;
// --identify reads one input; --show and --left can scan a whole potfile.
inline constexpr int IdentifyTimeoutMs = 20000;
inline constexpr int ShowTimeoutMs = 60000;
inline constexpr int LeftTimeoutMs = 60000;
// The flag that carries the recipe of hash mode 4000. Both the builder and
// the preview need the token: the preview quotes the value that follows it.
inline constexpr QLatin1StringView HashRecipe{"--hash-recipe"};
// The only hash mode that takes a hash recipe.
inline constexpr int RecipeHashType = 4000;
// The PCFG feed reads at most this many rulesets (PCFG_MAXROOT); more are
// refused only after the backend devices are set up.
inline constexpr int MaxPcfgRulesets = 16;
// GUI-only sentinel of the "Auto-detect" entry in the hash type combo. Hashcat
// has no CLI token for autodetect: it is requested by omitting -m, which is
// what CommandBuilder does for any hash type below zero. Never pass this to
// hashcat.
inline constexpr int AutoDetectHashType = -2;
// How long hashcat is given to answer the startup hash-type probe
inline constexpr int QueryTimeoutMs = 20000;
// Bounded wait for a canceled query at teardown; cancellation should return in
// milliseconds, this only keeps a wedged process from blocking the GUI forever.
inline constexpr int QueryTeardownMs = 2000;
// The runner retains at most this much output per stream; the rest is drained
// and discarded, and HashcatResult::truncated reports it. Large --show checks
// need room for several hundred thousand entries.
inline constexpr qsizetype QueryOutputLimitBytes = qsizetype{256} * 1024 * 1024;
} // namespace Hashcat

} // namespace AppConstants

#endif // APPCONSTANTS_H
