# AGENTS.md

Qt 6.8+, C++20, GCC/Clang only.
Flow: `main.cpp` -> `MainWindow` (`src/mainwindow.ui`) -> `CommandController` ->
`OptionCollector::collect()` -> `HashcatOptions` -> `CommandBuilder::build()` -> argv. Argv order
is frozen; preview, clipboard and tests depend on it.

## Verify

1. `cmake -B build`.
2. `cmake --build build --target clang-format` — rewrites files; run before build/tests.
3. `cmake --build build -j$(nproc)`.
4. `ctest --test-dir build --output-on-failure --no-tests=error -j$(nproc)`.

- Suite: `ctest --test-dir build -R '^tst_commandbuilder$' --output-on-failure`.
- Case: `QT_QPA_PLATFORM=offscreen ./build/tst_mainwindow freshWindowMatchesTheDefaultOptions`.
- Real `MainWindow` blocks offscreen: use `MainWindowFixture`/`hashcatStub`
  (`tests/mainwindowtesthelpers.h`) or `Ui::MainWindow` for layout only.

## Structure

- `hashcat-gui-core` is an OBJECT library (all app sources except `main.cpp`); keep OBJECT — static
  drops qrc objects and static initializers. Register sources in `HASHCAT_GUI_SOURCES`, tests in
  `HASHCAT_GUI_TESTS`; no globbing.
- `CommandBuilder`, `LaunchValidator`, `MaskLibrary`, `MaskBuilderState` and file/parser code stay
  UI-free; `OptionCollector`, `AttackModeView`, `CommandController`, `HashTypeController`,
  `SessionController` and `MaskController` take `Ui::MainWindow`; `PathListController` takes a
  single `QListWidget*`.
- Mask validation has one model pipeline (`MaskLibrary::validatePreset`/`validateCharsets`) used by
  the main advisory, builder, user library and launch validation; `MaskController` owns the mask
  form, pickers and template store; `MaskTemplatePanel`/`MaskBuilderPanel` own their tabs; the
  eight charset rows come from one `charsetRows()` accessor and Token Mask `cN=` overrides resolve
  through `FeedSettings::effectiveCharsets()`/`applyCharsetOverrides()`. The dialog is offered only
  in mask modes, templates and builder in Brute-force only, and template/builder Apply (plus the
  builder's Save-as) is disabled under `--hex-charset`.
- Mask-library previews are in-dialog only: `CommandController::previewTextForPreset()` clones the
  form's options and overwrites mask, charsets and increment, wired through
  `MaskController::setCommandPreviewProvider()`; selecting a template never writes the form — Apply
  does. The standalone dialog's fallback preview honors its hex-mode flag.
- New form widgets join `MainWindow::initStateWidgets()`; `collectStateWidgets()` is only the
  debug/test walk.
- Per-mode capabilities (mask, mask file, increment, wordlists, rules, min/max wordlists) are one
  table, `AttackModes::Table` in `src/attackmodeinfo.h`, `static_assert`-aligned with
  `AllAttackModes`; `CommandBuilder` and the views read from it — never re-derive mode behavior.
- Examples: `src/examples.h` (one `Entry` per mode), session JSONs in `src/sessions/`; new data
  files join `src/resources.qrc` + `Examples::DataFiles`. `src/sessions/data/**` is pinned
  `eol=lf`: bytes embed verbatim and hashcat reads them — CRLF breaks examples.
- `src/potfile/` is self-contained: read-only `--show`/`--left` through injectable
  `HashcatRunner::Query`.
- Paths resolve via `ProgramPath::forHashcat()`; argv keeps raw values. `PathMonitor` allows
  folders for wordlists/PCFG rulesets (ruleset needs `Grammar/grammar.txt`); tables are file-only.
  Mode 7 and PRINCE wordlists are one-shot lists, so `LaunchValidator` requires a file there
  (mode 7 unless `-O` or a rules pass). Unchecked rows stay in the session but are omitted from
  command and validation.
- Hash types load asynchronously: the hashcat process runs off the GUI thread; `QSettings` is read
  on the calling thread. The short JSON parse stays on the GUI thread. `HashTypeController` keeps
  the pending session id; actions stay disabled until the list loads.
- Hash type `-2` = GUI-only Auto-detect sentinel (`AppConstants::Hashcat::AutoDetectHashType`); any
  negative `hashType` omits `-m`, the only autodetect trigger. Unknown ids fall back with a warning.

## Launch

- `Executable::resolve()` is the only program-to-`QProcess` path; it returns empty on a PATH miss,
  missing file or non-executable. Settings text is display-only.
- `build()` inserts `--` before the positional tail only when a token starts with `-`; normal argv
  is byte-identical. `LaunchValidator` rejects NUL and C0/C1 except tab and refuses canonical path
  collisions.
- Windows: `powerShellScript()` via `-EncodedCommand` (also Tools -> Copy as PowerShell Script);
  user data never in `-Command`; overlong -> `CommandTooLong`. Unix: one fixed `sh -c` wrapper with
  hashcat/args as positional parameters, never spliced text.
- Preview/clipboard use the configured terminal's `CommandPreview::Dialect`, not the build
  platform; `pwsh` is Windows-only. Launch echo (`showLaunchCommand`) reads the real launch fields.
- Working directory = hashcat program's canonical directory. New/changed terminals require
  `tests/terminal-probe.sh` (live argv round-trip; needs a display); ctest only uses a stub.

## Adding a hashcat option

1. Field in `HashcatOptions` (`src/hashcatoptions.h`), default = widget start value.
2. `CommandBuilder::Parameter` + `parameterName()` + `build()` case; omit at default.
3. Widget in `src/mainwindow.ui`, add to `MainWindow::initStateWidgets()`, read in
   `OptionCollector::collect()`.
4. Case in `tests/tst_commandbuilder.cpp`.
5. If argv order changes, update `tests/data/golden_argv.json`; the example argv test pins all modes.

`CommandController` wires registered command widgets to the preview; the attack-mode combo uses
`attackIndexChanged()` instead.

## Persistence

- `WidgetStateSerializer` keys on widget object names (frozen format); combos store item data,
  never display text. `StateFile` envelope is frozen: versions bump only on renames; removed
  widgets go to `RetiredWidgetNames`; refuse newer versions, apply older with notes, never destroy
  unknown files.
- Serialization changes: update `tests/data/golden_session.json` and
  `tst_session::theSerializedKeySetIsFrozen`.
- Restored sessions bypass validators; `LaunchValidator` rechecks syntax, bounds, enumerations and
  path-role collisions (existence only where the role is known); `SettingsManager::getKey`
  rejects wrong-typed values. `SessionController::restore()` runs before `show()`; `save()` refuses
  before it.
- `SettingsManager`: `QSettings::IniFormat`; `setKey()` buffers until `sync()`, which never rewrites
  a malformed file. Keys/defaults in `AppConstants::SettingsKeys::All`; never set the organization
  name (it moves `AppDataLocation`).
- User mask templates bypass session serialization: `MaskLibraryStore`, owned by `MaskController`,
  reads/writes `AppDataLocation/mask-library.json` through `StateFile` (section `masklibrary`,
  version 1); a missing file is an empty writable store, a newer or unreadable one is read-only and
  refuses import/export. Entries normalize increment-off bounds, load notes (repairs or missing
  charset paths) make the store lossy for backup, and export refuses the store's own path.

## Conventions

- SPDX `GPL-3.0-or-later` header in every source, header and test.
- Production defines `QT_NO_CAST_FROM_ASCII`/`QT_NO_CAST_TO_ASCII`: use `QStringLiteral`,
  `QLatin1StringView` or `QString::fromUtf8` (tests exempt).
- Tokens, keys, defaults, file names go in `src/appconstants.h`. Fixed hashcat help stays
  untranslatable; non-QObject `tr()` needs `Q_DECLARE_TR_FUNCTIONS`.
- Catalogs: never run `lupdate`/`update_translations` unless asked; then run the
  `update_translations` target. New languages update `HASHCAT_GUI_TRANSLATIONS` +
  `AppConstants::Languages::Available`; `tst_translations` enforces the match.
- Tests: `TestEnvironment::run` (QStandardPaths test mode), friends (`MainWindowTestAccess`).
  Prefer `useMissingHashcatPath()`/`writeSearchableExecutable()` over Windows `QSKIP`; inject
  `HashcatRunner::Query` for read-only dialogs (`hashcatquerytesthelpers.h`). Add tests only for
  meaningful behavior; do not pad suites with low-value cases.
- Comments: short and concise; let clear code speak for itself.
- Commits: subject <=72 chars, capitalized, imperative, no period.
- Windows CI sets `HASHCAT_GUI_REQUIRE_SHELL_TESTS=1`: skipped shell round-trips in
  `tst_terminalcatalog` fail. Packaging configures with
  `-DBUILD_TESTING=OFF -DHASHCAT_GUI_REQUIRE_TRANSLATIONS=ON`; missing LinguistTools is a
  configure error.
