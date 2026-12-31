/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "checkeditemlist.h"
#include "commandbuilder.h"
#include "examples.h"
#include "hashcatoptions.h"
#include "mainwindow.h"
#include "mainwindowtestaccess.h"
#include "mainwindowtesthelpers.h"
#include "masklibrary.h"
#include "settingsmanager.h"
#include "shortcutsdialog.h"
#include "statefile.h"
#include "statewidgets.h"
#include "testenvironment.h"
#include "ui_mainwindow.h"
#include "usermasklibrary.h"
#include "widgetstateserializer.h"

#include <QAbstractItemView>
#include <QAction>
#include <QButtonGroup>
#include <QClipboard>
#include <QComboBox>
#include <QCompleter>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QTreeWidget>
#include <QWidget>
#include <algorithm>
#include <functional>
#include <utility>
#ifndef Q_OS_WIN
// POSIX kill()/pid_t: include-cleaner maps them past this C++ wrapper.
#include <csignal> // IWYU pragma: keep
#endif

using TestEnvironment::writeFile;

namespace
{
// The hash type an example session stores. The session file is the source of
// truth; the table only names the resource.
int exampleHashType(const Examples::Entry &entry)
{
    const StateFile::Document document =
        StateFile::readDocument(QString(entry.resource), AppConstants::FileSections::Session,
                                AppConstants::Sessions::Version);
    return document.values.value(QStringLiteral("comboBox_hash_type")).toInt();
}
} // namespace

// The widget half of the main window: defaults, gating, lists, examples
// and the hash-type query.
class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_fixture.init();
    }
    void cleanup()
    {
        m_fixture.cleanup();
    }
    void freshWindowMatchesTheDefaultOptions();
    void copyButtonHasAnIconWithoutATheme();
    void pathListsAcceptDrops();
    void rowButtonsFollowSelectionOnEveryList();
    void hashTypeComboIsSearchable();
    void hashTypeEditingFinishedRestoresTheSelectedName();
    void attackModeIdsTravelAsItemData();
    void widgetsFollowTheBuilderPredicates();
    void exampleSessionsCoverEveryAttackMode();
    void exampleSessionFilesAreValid();
    void exampleSessionsProduceTheGoldenArguments();
    void stateWidgetRegistryCoversTheForm();
    void loadExampleSessionNeedsAConfirmation();
    void loadExampleSessionAppliesTheBundledSession();
    void loadExampleSessionUnpacksItsDataFiles();
    void optionDependenciesFollowTheirCheckboxes();
    void removeAndKeepGuessingExcludeEachOther();
    void outfileJsonTakesOverFromTheFormatField();
    void potfileDisableTakesOverFromThePathField();
    void rulesFileFieldsObeyTheGeneratedSide();
    void modeHintFollowsTheAttackMode();
    void hashRecipeRowFollowsTheHashType();
    void widgetsFlowIntoTheOptions();
    void statusTimerReachesTheCommandLine();
    void skipAndLimitAcceptOnlyNumbers();
    void feedNumericFieldsHaveValidators();
    void deviceTypesAcceptOnlyTheSupportedOnes();
    void checkedWordlistsEndUpInTheCommand();
    void missingWordlistsAreMarked();
    void addingPathsKeepsTheListClean();
    void pcfgRulesetNameIsAddedFromTheField();
    void feedArgumentFieldKeepsRawTokens();
    void folderPathsAreMarked();
    void hashTypeComesFromTheItemData();
    void hashTypesAreFilledFromHashcat();
    void actionsWaitForThePendingHashType();
    void failedQueryReenablesTheHashTypeCombo_data();
    void failedQueryReenablesTheHashTypeCombo();
    void failedQueryShowsTheStderrLiterally();
    void failedQueryKeepsThePreviousListOnTheSameBinary();
    void changingTheBinaryReRunsTheQuery();
    void staleQueryDoesNotReplaceTheNewerList_data();
    void staleQueryDoesNotReplaceTheNewerList();
    void outfileSuggestionFollowsUntilTheUserTakesOver();
    void wordlistMoveSurvivesAMissingSelection();
    void tableMoveButtonsReorderRows();
    void theDefaultsMatchTheUiFiles();
    void switchingTheAttackModeRebuildsThePreviewOnce();
    void textEditsDebounceButTogglesAreImmediate();
    void destroyingTheWindowWithListRowsIsSafe();
    void everyCommandWidgetReachesThePreview();
    void listRowEventsRebuildThePreviewOnce();
    void changingTheBinaryKeepsTheAttackMode();
    void importingSettingsReRunsTheQueryWhenTheBinaryChanged();
    void aFailedReloadClearsTheHashTypes();
    void retryingTheSamePathAfterAFailureReQueries();
    void aReloadRebuildsThePreviewOnce();
    void anIdentifyResultDuringAReloadSaysTheListIsStillLoading();
    void menuMnemonicsAreUnique();
    void labelMnemonicsAreUnique();
    void primaryShortcutsAreSet();
    void tabShortcutsSwitchTabs();
    void keyboardShortcutsAreCollected();
    void applyingAKnownModeKeepsAnUnchangedInput();
    void applyingAnEditedInputWritesTheRawText();
    void anUnknownModeIsRefused();
    void maskLibraryApplyWritesWidgetsAndPreview();
    void maskLibraryDialogShowsTheCommandPreview();
    void maskAndCharsetProblemsFocusTheirFields();
    void maskFeedbackFollowsTheMask();
    void maskLibraryDialogGatesItsStore();
    void maskLibraryExportImportsBack();
    void maskLibraryBuilderIgnoresAMaskFilePath();
    void maskLibraryCharsetPickerKeepsThePath();
    void maskLibraryImportFailureLeavesTheStoreUnchanged();
    void maskLibraryEditsAnEntryInPlace();
    void maskLibraryMutationBacksUpALossyLoad();

private:
    MainWindowFixture m_fixture;
};

void TestMainWindow::freshWindowMatchesTheDefaultOptions()
{
    MainWindow window;

    // Ground truth spelled out: comparing build() against build() would let a
    // builder that emits nothing pass every run
    const QStringList expected{"--attack-mode", "0"};

    QCOMPARE(CommandBuilder::build(HashcatOptions{}), expected);
    QCOMPARE(MainWindowTestAccess::generateArguments(window), expected);

    // ... and that is what the preview shows, character for character
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_command->text(),
             expected.join(QLatin1Char(' ')));
}

// Without an icon theme there is no edit-copy symbol (Windows, minimal
// desktops); the style fallback must still give the text-less button an icon.
void TestMainWindow::copyButtonHasAnIconWithoutATheme()
{
    const QString theme = QIcon::themeName();
    QIcon::setThemeName(QStringLiteral("hashcat-gui-no-such-theme"));

    MainWindow window;
    const QIcon icon = MainWindowTestAccess::ui(window)->pushButton_copy_clipboard->icon();
    QVERIFY(!icon.isNull());
    const QPixmap pixmap = icon.pixmap(16, 16);
    QVERIFY(!pixmap.isNull());

    const QSize minimum =
        MainWindowTestAccess::ui(window)->pushButton_copy_clipboard->minimumSize();
    QVERIFY(minimum.width() >= pixmap.width());
    QCOMPARE(minimum.width(), minimum.height());

    QIcon::setThemeName(theme);
}

void TestMainWindow::primaryShortcutsAreSet()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    QCOMPARE(ui->pushButton_start->shortcut(), QKeySequence(QStringLiteral("Ctrl+Return")));
    QCOMPARE(ui->pushButton_copy_clipboard->shortcut(),
             QKeySequence(QStringLiteral("Ctrl+Shift+C")));
}

void TestMainWindow::tabShortcutsSwitchTabs()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    QAction *next = nullptr;
    QAction *previous = nullptr;
    const auto actions = window.findChildren<QAction *>();
    for (QAction *action : actions) {
        if (action->shortcut() == QKeySequence(QStringLiteral("Ctrl+PgDown"))) {
            next = action;
        } else if (action->shortcut() == QKeySequence(QStringLiteral("Ctrl+PgUp"))) {
            previous = action;
        }
    }
    if (next == nullptr || previous == nullptr) {
        QFAIL("tab navigation shortcuts not found");
    }

    const int count = ui->tabWidget_main->count();
    QVERIFY(count > 1);
    ui->tabWidget_main->setCurrentIndex(0);
    next->trigger();
    QCOMPARE(ui->tabWidget_main->currentIndex(), 1);
    previous->trigger();
    QCOMPARE(ui->tabWidget_main->currentIndex(), 0);
    previous->trigger();
    QCOMPARE(ui->tabWidget_main->currentIndex(), count - 1);
}

void TestMainWindow::keyboardShortcutsAreCollected()
{
    MainWindow window;
    const QList<ShortcutEntry> entries = combinedShortcuts(window);

    const auto has = [&entries](const QKeySequence &sequence, const QString &prefix,
                                const QString &scope) {
        return std::ranges::any_of(entries, [&](const ShortcutEntry &entry) {
            return entry.sequence == sequence && entry.scope == scope
                   && entry.description.startsWith(prefix);
        });
    };

    const QString mainScope = QStringLiteral("Main window");
    QVERIFY(has(QKeySequence(QStringLiteral("Ctrl+Return")), QStringLiteral("Start"), mainScope));
    QVERIFY(has(QKeySequence(QStringLiteral("Ctrl+Shift+C")), QStringLiteral("Copy"), mainScope));
    QVERIFY(
        has(QKeySequence(QStringLiteral("Ctrl+PgDown")), QStringLiteral("Next tab"), mainScope));
    QVERIFY(
        has(QKeySequence(QStringLiteral("Ctrl+PgUp")), QStringLiteral("Previous tab"), mainScope));
    QVERIFY(has(QKeySequence(Qt::Key_Delete), QStringLiteral("Remove selected"), mainScope));
    QVERIFY(has(QKeySequence(Qt::Key_Delete), QStringLiteral("Remove selected PCFG rulesets"),
                mainScope));
    QVERIFY(has(QKeySequence(QStringLiteral("Ctrl+Q")), QStringLiteral("Quit"), mainScope));

    QVERIFY(has(QKeySequence(QStringLiteral("F5")), QStringLiteral("Refresh"),
                QStringLiteral("Backend information")));
    QVERIFY(has(QKeySequence(QStringLiteral("F5")), QStringLiteral("Reload"),
                QStringLiteral("Potfile inspector")));
    QVERIFY(has(QKeySequence(QStringLiteral("Ctrl+C")), QStringLiteral("Copy selected"),
                QStringLiteral("Potfile table")));

    for (const ShortcutEntry &entry : entries) {
        QVERIFY(!entry.scope.isEmpty());
        QVERIFY(!entry.group.isEmpty());
        QVERIFY(!entry.description.isEmpty());
        QVERIFY(!entry.sequence.isEmpty());
    }

    ShortcutsDialog dialog(entries);
    auto *tree = dialog.findChild<QTreeWidget *>(QStringLiteral("treeWidget_shortcuts"));
    QVERIFY(tree);

    const std::function<int(const QTreeWidgetItem *)> countLeaves =
        [&countLeaves](const QTreeWidgetItem *item) {
            if (item->childCount() == 0) {
                return 1;
            }
            int count = 0;
            for (int i = 0; i < item->childCount(); ++i) {
                count += countLeaves(item->child(i));
            }
            return count;
        };

    int rows = 0;
    QStringList scopes;
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        const QTreeWidgetItem *scope = tree->topLevelItem(i);
        scopes.append(scope->text(0));
        rows += countLeaves(scope);
    }
    QCOMPARE(rows, entries.size());
    QCOMPARE(scopes.count(mainScope), 1);
    QCOMPARE(scopes.count(QStringLiteral("Backend information")), 1);
    QCOMPARE(scopes.count(QStringLiteral("Potfile inspector")), 1);
    QCOMPARE(scopes.count(QStringLiteral("Potfile table")), 1);
}

// The path lists accept drops; feed arguments are typed values, not paths.
void TestMainWindow::pathListsAcceptDrops()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    for (QListWidget *list :
         {ui->listWidget_wordlist, ui->listWidget_pcfg_rulesets, ui->listWidget_tables}) {
        QVERIFY2(list->acceptDrops(), qPrintable(list->objectName()));
        QVERIFY2(list->viewport()->acceptDrops(), qPrintable(list->objectName()));
        QCOMPARE(list->dragDropMode(), QAbstractItemView::DropOnly);
    }
    QVERIFY(!ui->listWidget_feed_arguments->acceptDrops());
    QVERIFY(!ui->listWidget_feed_arguments->viewport()->acceptDrops());
}

// Every list gates Remove/Up/Down on a selection, not on the last mouse click.
void TestMainWindow::rowButtonsFollowSelectionOnEveryList()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    struct Row {
        QListWidget *list;
        QAbstractButton *remove;
        QAbstractButton *up;
        QAbstractButton *down;
    };
    const QList<Row> rows{
        {ui->listWidget_wordlist, ui->pushButton_remove_wordlist, ui->toolButton_wordlist_move_up,
         ui->toolButton_wordlist_move_down},
        {ui->listWidget_pcfg_rulesets, ui->pushButton_remove_pcfg_ruleset,
         ui->toolButton_pcfg_ruleset_up, ui->toolButton_pcfg_ruleset_down},
        {ui->listWidget_tables, ui->pushButton_remove_table, ui->toolButton_table_up,
         ui->toolButton_table_down},
        {ui->listWidget_feed_arguments, ui->pushButton_remove_feed_argument,
         ui->toolButton_feed_argument_up, ui->toolButton_feed_argument_down},
    };

    for (const Row &row : rows) {
        const QByteArray name = row.list->objectName().toLatin1();
        row.list->clear();
        row.list->addItem(QStringLiteral("row"));

        QVERIFY2(!row.remove->isEnabled(), name);
        QVERIFY2(!row.up->isEnabled(), name);
        QVERIFY2(!row.down->isEnabled(), name);

        row.list->setCurrentRow(0);
        QVERIFY2(row.remove->isEnabled(), name);
        QVERIFY2(row.up->isEnabled(), name);
        QVERIFY2(row.down->isEnabled(), name);

        row.list->clearSelection();
        QVERIFY2(!row.remove->isEnabled(), name);
        QVERIFY2(!row.up->isEnabled(), name);
        QVERIFY2(!row.down->isEnabled(), name);
    }
}

void TestMainWindow::hashTypeComboIsSearchable()
{
    MainWindow window;
    auto *combo = MainWindowTestAccess::ui(window)->comboBox_hash_type;

    QVERIFY(combo->isEditable());
    QCompleter *completer = combo->completer();
    if (completer == nullptr) {
        QFAIL("the hash type combo has no completer");
    }

    // The list is refilled as hashcat changes, so the completer follows the
    // combo's own model instead of a snapshot taken at construction.
    QVERIFY(completer->model() == combo->model());

    combo->clear();
    combo->addItem(QStringLiteral("MD5"), 0U);
    combo->addItem(QStringLiteral("NTLM"), 1000U);

    completer->setCompletionPrefix(QStringLiteral("nt"));
    QCOMPARE(completer->completionCount(), 1);
    QCOMPARE(completer->currentCompletion(), QStringLiteral("NTLM"));

    completer->setCompletionPrefix(QStringLiteral("nope"));
    QCOMPARE(completer->completionCount(), 0);
}

void TestMainWindow::hashTypeEditingFinishedRestoresTheSelectedName()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_hash_type->clear();
    ui->comboBox_hash_type->addItem(QStringLiteral("1000 | NTLM"), 1000);
    ui->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    ui->comboBox_hash_type->setCurrentIndex(0);
    QLineEdit *editor = ui->comboBox_hash_type->lineEdit();

    // NoInsert leaves an unmatched name in the editor; leaving the field
    // restores the selected item and the command keeps its id.
    editor->setText(QStringLiteral("9999 | Bogus"));
    QVERIFY(QMetaObject::invokeMethod(editor, "editingFinished"));
    QCOMPARE(editor->text(), QStringLiteral("1000 | NTLM"));
    QCOMPARE(ui->comboBox_hash_type->currentData().toInt(), 1000);
    const QStringList withNtlm{"--hash-type", "1000", "--attack-mode", "0"};
    QCOMPARE(MainWindowTestAccess::generateArguments(window), withNtlm);

    // A fully typed name is an intentional choice and selects its id.
    editor->setText(QStringLiteral("0 | MD5"));
    QVERIFY(QMetaObject::invokeMethod(editor, "editingFinished"));
    QCOMPARE(editor->text(), QStringLiteral("0 | MD5"));
    QCOMPARE(ui->comboBox_hash_type->currentData().toInt(), 0);
    const QStringList withMd5{"--hash-type", "0", "--attack-mode", "0"};
    QCOMPARE(MainWindowTestAccess::generateArguments(window), withMd5);

    // Case-insensitive, like the completer.
    editor->setText(QStringLiteral("1000 | ntlm"));
    QVERIFY(QMetaObject::invokeMethod(editor, "editingFinished"));
    QCOMPARE(editor->text(), QStringLiteral("1000 | NTLM"));
    QCOMPARE(ui->comboBox_hash_type->currentData().toInt(), 1000);
    QCOMPARE(MainWindowTestAccess::generateArguments(window), withNtlm);

    // A bare id selects its entry, so the user can type the mode number.
    editor->setText(QStringLiteral("0 | MD5"));
    QVERIFY(QMetaObject::invokeMethod(editor, "editingFinished"));
    editor->setText(QStringLiteral("1000"));
    QVERIFY(QMetaObject::invokeMethod(editor, "editingFinished"));
    QCOMPARE(editor->text(), QStringLiteral("1000 | NTLM"));
    QCOMPARE(ui->comboBox_hash_type->currentData().toInt(), 1000);

    // A unique mode name without the id prefix does the same.
    editor->setText(QStringLiteral("md5"));
    QVERIFY(QMetaObject::invokeMethod(editor, "editingFinished"));
    QCOMPARE(editor->text(), QStringLiteral("0 | MD5"));
    QCOMPARE(ui->comboBox_hash_type->currentData().toInt(), 0);
}

void TestMainWindow::attackModeIdsTravelAsItemData()
{
    MainWindow window;

    const QList<int> expected{0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 12, 13};
    QList<int> actual;
    for (int i = 0; i < MainWindowTestAccess::ui(window)->comboBox_attack->count(); ++i) {
        actual << MainWindowTestAccess::ui(window)->comboBox_attack->itemData(i).toInt();
    }
    QCOMPARE(actual, expected);

    // The displayed text is what a translation replaces; the id is what has
    // to reach -a.
    for (int i = 0; i < MainWindowTestAccess::ui(window)->comboBox_attack->count(); ++i) {
        MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(i);
        QCOMPARE(int(MainWindowTestAccess::collectHashcatOptions(window).attackMode),
                 expected.at(i));
        QVERIFY(MainWindowTestAccess::ui(window)->comboBox_attack->itemData(i).isValid());
    }
}

// Which widgets each mode shows. The predicates are the builder's own, so the
// form and the command line cannot drift apart; tst_commandbuilder::predicates
// checks the same table (testenvironment.h). Groups are hidden, not disabled,
// because a disabled group still takes its share of the tab. A hidden widget
// reports isHidden(); the window is never shown here, so isVisible() would
// answer for the window.
void TestMainWindow::widgetsFollowTheBuilderPredicates()
{
    MainWindow window;

    const auto shown = [](QWidget *widget) { return !widget->isHidden(); };

    for (int i = 0; i < MainWindowTestAccess::ui(window)->comboBox_attack->count(); ++i) {
        // -1 first, so that every iteration really changes the index and runs
        // attackIndexChanged()
        MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(-1);
        MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(i);

        const AttackMode mode = static_cast<AttackMode>(
            MainWindowTestAccess::ui(window)->comboBox_attack->currentData().toInt());

        const TestEnvironment::AttackModeCapabilities *expected = nullptr;
        for (const TestEnvironment::AttackModeCapabilities &candidate :
             TestEnvironment::attackModeCapabilities()) {
            if (candidate.mode == mode) {
                expected = &candidate;
            }
        }
        QVERIFY2(expected, "no expectation written down for this attack mode");

        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_wordlists), expected->wordlists);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_rules), expected->rules);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_wordlist_rules),
                 expected->ruleLeft || expected->ruleRight);
        // The rule fields stay enabled-gated: they live inside a group that
        // the mode may share with the other rule.
        QCOMPARE(MainWindowTestAccess::ui(window)->label_rule_left->isEnabled(),
                 expected->ruleLeft);
        QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_rule_left->isEnabled(),
                 expected->ruleLeft);
        QCOMPARE(MainWindowTestAccess::ui(window)->label_rule_right->isEnabled(),
                 expected->ruleRight);
        QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_rule_right->isEnabled(),
                 expected->ruleRight);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_mask), expected->mask);
        // The hex-charset checkbox lives inside the charset group and takes
        // its visibility from it: same predicate, so the group carries it.
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_custom_charset),
                 expected->customCharset);

        // The feed modes get a group each; mode 9 gets one extra row: the
        // settings line that bounds a run whose words come from the hash file.
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_pcfg), mode == AttackMode::Pcfg);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_table),
                 mode == AttackMode::Table);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_feed),
                 mode == AttackMode::Generic);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_prince),
                 mode == AttackMode::Prince);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->groupBox_tokenmask),
                 mode == AttackMode::TokenMask);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->label_association_settings),
                 mode == AttackMode::Association);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->lineEdit_association_settings),
                 mode == AttackMode::Association);

        // Inside the wordlist group: the options only the modes that read a
        // wordlist (and that hashcat lets name an encoding) take.
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->checkBox_hex_wordlist),
                 expected->hexWordlist);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->label_encoding_from),
                 expected->wordlistEncoding);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->lineEdit_encoding_from),
                 expected->wordlistEncoding);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->label_encoding_to),
                 expected->wordlistEncoding);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->lineEdit_encoding_to),
                 expected->wordlistEncoding);

        // Inside the mask group: hashcat 8.0.0 refuses -i in mode 12.
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->checkBox_increment), expected->increment);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->checkBox_increment_inverse),
                 expected->increment);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->label_increment_min), expected->increment);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->spinBox_increment_min),
                 expected->increment);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->label_increment_max), expected->increment);
        QCOMPARE(shown(MainWindowTestAccess::ui(window)->spinBox_increment_max),
                 expected->increment);
    }
}

// Every supported attack mode has exactly one example, and the examples do not
// repeat a hash type or a password: the set is meant to exercise the modes,
// not to test the same hash ten times.
void TestMainWindow::exampleSessionsCoverEveryAttackMode()
{
    MainWindow window;

    int modeCount = 0;
    for (const AttackMode mode : AllAttackModes) {
        ++modeCount;
        int examples = 0;
        for (const Examples::Entry &entry : Examples::All) {
            if (entry.attackMode == mode) {
                ++examples;
            }
        }
        QVERIFY2(examples == 1, qPrintable(QStringLiteral("mode %1 has %2 examples")
                                               .arg(static_cast<int>(mode))
                                               .arg(examples)));

        QAction *action = exampleAction(window, mode);
        QVERIFY2(
            action,
            qPrintable(QStringLiteral("mode %1 has no menu entry").arg(static_cast<int>(mode))));
        QCOMPARE(action->data().toInt(), static_cast<int>(mode));
    }

    QCOMPARE(MainWindowTestAccess::ui(window)->menuLoadExampleSession->actions().size(), modeCount);

    QSet<int> hashTypes;
    QSet<QString> passwords;
    for (const Examples::Entry &entry : Examples::All) {
        QVERIFY2(QFile::exists(QString(entry.resource)), qPrintable(QString(entry.resource)));
        const int hashType = exampleHashType(entry);
        QVERIFY2(!hashTypes.contains(hashType),
                 qPrintable(QStringLiteral("hash type %1 is used twice").arg(hashType)));
        hashTypes.insert(hashType);
        QVERIFY(!entry.password.isEmpty());
        const QString password = QString(entry.password);
        QVERIFY2(!passwords.contains(password),
                 qPrintable(QStringLiteral("password %1 is used twice").arg(password)));
        passwords.insert(password);
    }

    for (const QLatin1StringView &resource : Examples::DataFiles) {
        QVERIFY2(QFile::exists(QString(resource)), qPrintable(QString(resource)));
    }
}

// The examples that ship in the binary have to stay valid sessions: every
// widget a session stores is named, and applying one leaves no value behind.
void TestMainWindow::exampleSessionFilesAreValid()
{
    MainWindow window;

    for (const Examples::Entry &entry : Examples::All) {
        const QString file = QString(entry.resource);
        QVERIFY2(QFile::exists(file), qPrintable(file));

        const StateFile::Document document = StateFile::readDocument(
            file, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
        QVERIFY2(document.status != StateFile::Status::Unreadable, qPrintable(document.error));
        QCOMPARE(document.version, AppConstants::Sessions::Version);
        QVERIFY(document.otherSections.isEmpty());

        // The hash type list normally arrives from hashcat in the background;
        // the tests only need the entry the example names.
        const int hashType = document.values.value(QStringLiteral("comboBox_hash_type")).toInt();
        MainWindowTestAccess::ui(window)->comboBox_hash_type->clear();
        MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QString::number(hashType),
                                                                      hashType);

        const QStringList notes = MainWindowTestAccess::applySessionFile(window, document);
        QVERIFY2(notes.isEmpty(),
                 qPrintable(QStringLiteral("%1: %2").arg(file, notes.join(QLatin1Char('\n')))));

        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_attack->currentData().toInt(),
                 static_cast<int>(entry.attackMode));
        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->currentData().toInt(),
                 hashType);

        // A widget added later must be added to every example as well, or
        // loading one would leave that widget at whatever the user had in the
        // form.
        const QJsonObject state = WidgetStateSerializer::toJson(
            MainWindowTestAccess::stateWidgets(window), {AppConstants::Files::PreviewWidget});
        QStringList missing;
        for (auto it = state.constBegin(); it != state.constEnd(); ++it) {
            if (!document.values.contains(it.key())) {
                missing << it.key();
            }
        }
        QVERIFY2(missing.isEmpty(), qPrintable(QStringLiteral("%1 does not name: %2")
                                                   .arg(file, missing.join(QStringLiteral(", ")))));

        // A data path that no resource is bundled under would fail only when
        // the example is loaded, with a missing wordlist or rules file.
        QStringList paths;
        TestEnvironment::collectExamplePaths(document.values, &paths);
        for (const QString &path : std::as_const(paths)) {
            const QString name = QFileInfo(path).fileName();
            bool found = false;
            for (const QLatin1StringView &resource : Examples::DataFiles) {
                if (QFileInfo(QString(resource)).fileName() == name) {
                    found = true;
                    break;
                }
            }
            QVERIFY2(found,
                     qPrintable(
                         QStringLiteral("%1 names %2, which has no bundled file").arg(file, path)));
        }
    }
}

// The full argv of every example, pinned token by token. The <examples>/
// token keeps the snapshot free of the unpacked test-mode directory.
void TestMainWindow::exampleSessionsProduceTheGoldenArguments()
{
    const QString goldenPath = QStringLiteral(QT_TESTCASE_SOURCEDIR "/tests/data/golden_argv.json");
    QFile goldenFile(goldenPath);
    QVERIFY2(goldenFile.open(QIODevice::ReadOnly), qPrintable(goldenPath));
    const QJsonDocument goldenDocument = QJsonDocument::fromJson(goldenFile.readAll());
    QVERIFY2(goldenDocument.isObject(), qPrintable(goldenPath));
    const QJsonObject golden = goldenDocument.object();

    QStringList seen;
    for (const Examples::Entry &entry : Examples::All) {
        const QString file = QString(entry.resource);
        const StateFile::Document document = StateFile::readDocument(
            file, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
        QVERIFY2(document.status != StateFile::Status::Unreadable, qPrintable(document.error));

        // A fresh window per example: no value may come from the one before.
        MainWindow window;
        // The hash type list arrives from hashcat in the background; the
        // example only needs the entry it names.
        const int hashType = exampleHashType(entry);
        MainWindowTestAccess::ui(window)->comboBox_hash_type->clear();
        MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QString::number(hashType),
                                                                      hashType);

        const QStringList notes = MainWindowTestAccess::applySessionFile(window, document);
        QVERIFY2(notes.isEmpty(),
                 qPrintable(QStringLiteral("%1: %2").arg(file, notes.join(QLatin1Char('\n')))));

        QString key = QFileInfo(file).completeBaseName();
        key.remove(QStringLiteral("example_"));
        seen << key;
        const QStringList arguments = MainWindowTestAccess::generateArguments(window);

        QVERIFY2(golden.contains(key),
                 qPrintable(QStringLiteral("%1 has no golden argv").arg(file)));
        const QJsonArray values = golden.value(key).toArray();
        QStringList expected;
        for (const auto &value : values) {
            expected << value.toString();
        }
        QCOMPARE(arguments, expected);
    }

    // A deleted example must not leave a stale snapshot behind.
    QStringList expectedKeys = golden.keys();
    seen.sort();
    expectedKeys.sort();
    QCOMPARE(seen, expectedKeys);
}

// A widget added to the form without a registry entry would disappear from
// both the session and the command wiring in a release build.
void TestMainWindow::stateWidgetRegistryCoversTheForm()
{
    MainWindow window;
    const StateWidgetLists expected = collectStateWidgets(&window);
    const StateWidgetLists &actual = MainWindowTestAccess::stateWidgets(window);
    const auto names = [](const auto &list) {
        QStringList result;
        for (const auto *widget : list) {
            result << widget->objectName();
        }
        return result;
    };

    // Order matters: the notes for several wrong-typed values follow it.
    QCOMPARE(names(actual.lineEdits), names(expected.lineEdits));
    QCOMPARE(names(actual.checkBoxes), names(expected.checkBoxes));
    QCOMPARE(names(actual.comboBoxes), names(expected.comboBoxes));
    QCOMPARE(names(actual.radioButtons), names(expected.radioButtons));
    QCOMPARE(names(actual.spinBoxes), names(expected.spinBoxes));
    QCOMPARE(names(actual.doubleSpinBoxes), names(expected.doubleSpinBoxes));
    QCOMPARE(names(actual.listWidgets), names(expected.listWidgets));
}

// Like a reset, loading an example throws away the session in the form, so
// declining the question has to leave it untouched.
void TestMainWindow::loadExampleSessionNeedsAConfirmation()
{
    MainWindow window;
    MainWindowTestAccess::ui(window)->lineEdit_session->setText(QStringLiteral("keepMe"));

    QAction *action = exampleAction(window, AttackMode::BruteForce);
    QVERIFY(action);
    QCOMPARE(action->text(), QStringLiteral("Brute-force"));

    TestEnvironment::ModalRecorder recorder;
    recorder.start();

    action->trigger();

    QVERIFY(recorder.messageBoxSeen);
    QCOMPARE(recorder.title, QStringLiteral("Load example session"));
    QVERIFY(recorder.text.contains(QStringLiteral("lost")));
    QVERIFY(recorder.text.contains(QStringLiteral("should recover the password Nice!98")));
    // The recorder closed the box without confirming: nothing was loaded.
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_session->text(), QStringLiteral("keepMe"));
}

// Confirming the question loads the bundled example through the same path an
// imported session takes.
void TestMainWindow::loadExampleSessionAppliesTheBundledSession()
{
    MainWindow window;
    MainWindowTestAccess::ui(window)->comboBox_hash_type->clear();
    MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QStringLiteral("1400 | SHA2-256"),
                                                                  1400);

    QAction *action = exampleAction(window, AttackMode::BruteForce);
    QVERIFY(action);

    TestEnvironment::ModalRecorder recorder;
    recorder.acceptConfirmation = true;
    recorder.start();

    action->trigger();

    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_attack->currentData().toInt(), 3);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->currentData().toInt(), 1400);
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_hashfile->text(),
             QStringLiteral("ee3d96862a7b0806e6e0ad7861c46ea2d0b25a5eb9607cf5c837eb9906ca53b6"));
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_mask->text(),
             QStringLiteral("?u?1?1?1?2?d?d"));
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_custom_charset1->text(),
             QStringLiteral("?l?u"));
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_custom_charset2->text(),
             QStringLiteral("!@#$"));
    QVERIFY(MainWindowTestAccess::ui(window)->checkBox_custom_charset1->isChecked());
    QVERIFY(MainWindowTestAccess::ui(window)->checkBox_custom_charset2->isChecked());
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_command->text().contains(
        QStringLiteral("--attack-mode 3")));
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_command->text().contains(
        QStringLiteral("--hash-type 1400")));
}

// The data an example names lives in the resources, so loading it has to
// unpack every file and replace the token before the session is applied.
void TestMainWindow::loadExampleSessionUnpacksItsDataFiles()
{
    MainWindow window;
    MainWindowTestAccess::ui(window)->comboBox_hash_type->clear();
    MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);

    QAction *action = exampleAction(window, AttackMode::Straight);
    QVERIFY(action);

    TestEnvironment::ModalRecorder recorder;
    recorder.acceptConfirmation = true;
    recorder.start();

    action->trigger();

    const QString directory =
        QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
            .filePath(QString(Examples::DataDirectory));
    for (const QLatin1StringView &resource : Examples::DataFiles) {
        const QString path = QDir(directory).filePath(QFileInfo(QString(resource)).fileName());
        QVERIFY2(QFile::exists(path), qPrintable(path));
    }

    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_attack->currentData().toInt(), 0);
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_command->text().contains(
        QDir::toNativeSeparators(directory)));
    QVERIFY(!MainWindowTestAccess::ui(window)->lineEdit_command->text().contains(
        QString(Examples::DataPrefix)));
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_command->text().contains(
        QDir::toNativeSeparators(QDir(directory).filePath(QStringLiteral("straight.rule")))));
}

void TestMainWindow::optionDependenciesFollowTheirCheckboxes()
{
    MainWindow window;
    // A mask mode keeps the increment widgets out of the disabled mask group,
    // so the test observes their own dependency and not the group's.
    MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(2); // brute-force

    // A fresh window: every dependent value starts switched off.
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_increment_min->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_increment_max->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->checkBox_increment_inverse->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_status_timer->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_hwmon_temp_abort->isEnabled());

    MainWindowTestAccess::ui(window)->checkBox_increment->setChecked(true);
    QVERIFY(MainWindowTestAccess::ui(window)->spinBox_increment_min->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->spinBox_increment_max->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->label_increment_min->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->label_increment_max->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->checkBox_increment_inverse->isEnabled());
    MainWindowTestAccess::ui(window)->checkBox_increment->setChecked(false);
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_increment_min->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_increment_max->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->checkBox_increment_inverse->isEnabled());

    MainWindowTestAccess::ui(window)->checkBox_status->setChecked(true);
    QVERIFY(MainWindowTestAccess::ui(window)->spinBox_status_timer->isEnabled());
    MainWindowTestAccess::ui(window)->checkBox_status->setChecked(false);
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_status_timer->isEnabled());

    MainWindowTestAccess::ui(window)->checkBox_hwmon_temp_abort->setChecked(true);
    QVERIFY(MainWindowTestAccess::ui(window)->spinBox_hwmon_temp_abort->isEnabled());
    MainWindowTestAccess::ui(window)->checkBox_hwmon_temp_abort->setChecked(false);
    QVERIFY(!MainWindowTestAccess::ui(window)->spinBox_hwmon_temp_abort->isEnabled());

    // The potfile path row goes dark while the potfile is turned off; the
    // builder drops the path for as long (potfileDisableTakesOver below).
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_potfile_path->isEnabled());
    MainWindowTestAccess::ui(window)->checkBox_potfile_disable->setChecked(true);
    QVERIFY(!MainWindowTestAccess::ui(window)->lineEdit_potfile_path->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->pushButton_open_potfile_path->isEnabled());
    MainWindowTestAccess::ui(window)->checkBox_potfile_disable->setChecked(false);
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_potfile_path->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->pushButton_open_potfile_path->isEnabled());
}

void TestMainWindow::removeAndKeepGuessingExcludeEachOther()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    QVERIFY(ui->checkBox_remove->isEnabled());
    QVERIFY(ui->checkBox_keep_guessing->isEnabled());

    ui->checkBox_remove->setChecked(true);
    QVERIFY(ui->checkBox_remove->isEnabled());
    QVERIFY(!ui->checkBox_keep_guessing->isEnabled());

    // A restored session can carry both; both stay enabled so one can be
    // cleared instead of leaving the pair stuck.
    ui->checkBox_keep_guessing->setChecked(true);
    QVERIFY(ui->checkBox_remove->isEnabled());
    QVERIFY(ui->checkBox_keep_guessing->isEnabled());

    ui->checkBox_remove->setChecked(false);
    QVERIFY(!ui->checkBox_remove->isEnabled());
    QVERIFY(ui->checkBox_keep_guessing->isEnabled());

    ui->checkBox_keep_guessing->setChecked(false);
    QVERIFY(ui->checkBox_remove->isEnabled());
    QVERIFY(ui->checkBox_keep_guessing->isEnabled());
}

// JSON and the format field are exclusive: the box takes the field over,
// keeps its value, and the builder suppresses --outfile-format.
void TestMainWindow::outfileJsonTakesOverFromTheFormatField()
{
    MainWindow window;

    MainWindowTestAccess::ui(window)->checkBox_outfile->setChecked(true);
    MainWindowTestAccess::ui(window)->lineEdit_outfile_format->setText(QStringLiteral("1,2,3"));
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_outfile_format->isEnabled());

    MainWindowTestAccess::ui(window)->checkBox_outfile_json->setChecked(true);
    QVERIFY(!MainWindowTestAccess::ui(window)->lineEdit_outfile_format->isEnabled());
    // The value survives, so switching back restores what was typed.
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_outfile_format->text(),
             QStringLiteral("1,2,3"));
    QVERIFY(!MainWindowTestAccess::generateArguments(window).contains(
        QStringLiteral("--outfile-format")));

    MainWindowTestAccess::ui(window)->checkBox_outfile_json->setChecked(false);
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_outfile_format->isEnabled());
    QCOMPARE(MainWindowTestAccess::generateArguments(window).value(
                 MainWindowTestAccess::generateArguments(window).indexOf(
                     QStringLiteral("--outfile-format"))
                 + 1),
             QStringLiteral("1,2,3"));

    // The rules-concat box only exists next to the files it joins; the
    // generated-rules radio is the other half of the same choice.
    QVERIFY(MainWindowTestAccess::ui(window)->checkBox_rules_concat->isEnabled());
    MainWindowTestAccess::ui(window)->radioButton_generate_rules->setChecked(true);
    QVERIFY(!MainWindowTestAccess::ui(window)->checkBox_rules_concat->isEnabled());
    MainWindowTestAccess::ui(window)->radioButton_use_rules_file->setChecked(true);
    QVERIFY(MainWindowTestAccess::ui(window)->checkBox_rules_concat->isEnabled());
}

// The disable box takes the path over, keeps its value, and the builder
// suppresses --potfile-path - the JSON/format takeover again. A refusal
// would point at a field the box has just disabled.
void TestMainWindow::potfileDisableTakesOverFromThePathField()
{
    MainWindow window;

    MainWindowTestAccess::ui(window)->lineEdit_potfile_path->setText(
        QStringLiteral("/tmp/custom.pot"));
    QVERIFY(
        MainWindowTestAccess::generateArguments(window).contains(QStringLiteral("--potfile-path")));

    MainWindowTestAccess::ui(window)->checkBox_potfile_disable->setChecked(true);
    QVERIFY(!MainWindowTestAccess::ui(window)->lineEdit_potfile_path->isEnabled());
    // The value survives, so switching back restores what was typed.
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_potfile_path->text(),
             QStringLiteral("/tmp/custom.pot"));
    const QStringList disabled = MainWindowTestAccess::generateArguments(window);
    QVERIFY(disabled.contains(QStringLiteral("--potfile-disable")));
    QVERIFY(!disabled.contains(QStringLiteral("--potfile-path")));

    MainWindowTestAccess::ui(window)->checkBox_potfile_disable->setChecked(false);
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_potfile_path->isEnabled());
    QCOMPARE(MainWindowTestAccess::generateArguments(window).value(
                 MainWindowTestAccess::generateArguments(window).indexOf(
                     QStringLiteral("--potfile-path"))
                 + 1),
             QStringLiteral("/tmp/custom.pot"));
}

// An import applies the file boxes without touching the radio pair, so a
// session that checks one under the generated side must not enable its field:
// the whole rules choice belongs to updateRulesDependencies().
void TestMainWindow::rulesFileFieldsObeyTheGeneratedSide()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->radioButton_generate_rules->setChecked(true);
    QVERIFY(!ui->lineEdit_rulesfile_1->isEnabled());
    QVERIFY(!ui->pushButton_open_rulesfile_1->isEnabled());

    QJsonObject values;
    values.insert(QStringLiteral("checkBox_rulesfile_1"), true);
    values.insert(QStringLiteral("radioButton_generate_rules"), true);
    values.insert(QStringLiteral("radioButton_use_rules_file"), false);
    StateFile::Document document;
    document.status = StateFile::Status::Read;
    document.version = AppConstants::Sessions::Version;
    document.values = values;
    QVERIFY(MainWindowTestAccess::applySessionFile(window, document).isEmpty());

    QVERIFY(!ui->lineEdit_rulesfile_1->isEnabled());
    QVERIFY(!ui->pushButton_open_rulesfile_1->isEnabled());

    // The files side takes the checked box over; unchecking it switches the
    // field off again without touching the side.
    ui->radioButton_use_rules_file->setChecked(true);
    QVERIFY(ui->lineEdit_rulesfile_1->isEnabled());
    QVERIFY(ui->pushButton_open_rulesfile_1->isEnabled());
    ui->checkBox_rulesfile_1->setChecked(false);
    QVERIFY(!ui->lineEdit_rulesfile_1->isEnabled());
    QVERIFY(!ui->pushButton_open_rulesfile_1->isEnabled());
}

// The hint under the mode selector has to tell the user what the mode needs,
// otherwise the launch validation is the first thing that explains it.
void TestMainWindow::modeHintFollowsTheAttackMode()
{
    MainWindow window;

    struct Expectation {
        AttackMode mode;
        QString hint;
    };
    // The hints wrap at the tab width (wordWrap in the .ui file), so the
    // texts carry no breaks - see the comment in modeHint().
    const QList<Expectation> expectations{
        {AttackMode::Straight, QStringLiteral("This mode needs at least one wordlist.")},
        {AttackMode::Combination,
         QStringLiteral("This mode needs exactly 2 wordlists (left, right); "
                        "the right one must be a file.")},
        {AttackMode::BruteForce, QStringLiteral("This mode needs a mask.")},
        {AttackMode::Pcfg,
         QStringLiteral("This mode runs hashcat’s bundled default-passwords ruleset; "
                        "name one or more to use your own.")},
        {AttackMode::Table, QStringLiteral("This mode needs one wordlist and at least one table.")},
        {AttackMode::HybridWordMask, QStringLiteral("This mode needs a wordlist and a mask.")},
        {AttackMode::HybridMaskWord,
         QStringLiteral("This mode needs a wordlist and a mask; the wordlist must be a file "
                        "unless -O or rules are used.")},
        {AttackMode::Generic,
         QStringLiteral("This mode needs a feed. Arguments depend on the feed: "
                        "random and stdin need none, wordlist needs a path.")},
        {AttackMode::Association,
         QStringLiteral("This mode needs at most one wordlist. Without one the words come from "
                        "the hash file and the settings line can bound the run; with one the "
                        "two files are paired by line.")},
        {AttackMode::Prince,
         QStringLiteral(
             "This mode needs exactly one wordlist file; it builds chains of its words.")},
        {AttackMode::Hybrid,
         QStringLiteral("This mode needs a mask with exactly one ?w; a ?q after ?w "
                        "names a second wordlist, which must be a file.")},
        {AttackMode::TokenMask,
         QStringLiteral("This mode needs a mask whose ?1–?8 charsets hold whole tokens "
                        "(a file of tokens or an inline set).")},
    };

    for (int i = 0; i < MainWindowTestAccess::ui(window)->comboBox_attack->count(); ++i) {
        MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(-1);
        MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(i);

        const AttackMode mode = static_cast<AttackMode>(
            MainWindowTestAccess::ui(window)->comboBox_attack->currentData().toInt());

        const Expectation *expected = nullptr;
        for (const Expectation &candidate : expectations) {
            if (candidate.mode == mode) {
                expected = &candidate;
            }
        }
        if (expected == nullptr) {
            QFAIL("no expectation written down for this attack mode");
        }

        QCOMPARE(MainWindowTestAccess::ui(window)->label_mode_hint->text(), expected->hint);
    }
}

// The launch validation works on what the window collects: what the widgets
// show is what it complains about. The recipe row exists only for hash mode
// 4000, and the recipe is one quoted argument.
void TestMainWindow::hashRecipeRowFollowsTheHashType()
{
    MainWindow window;

    // A fresh window selects Auto-detect (or has no items yet), so no recipe
    // row is shown.
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_hash_recipe->isHidden());

    MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QStringLiteral("4000 | recipe"),
                                                                  4000);
    MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QStringLiteral("1000 | NTLM"),
                                                                  1000);

    const int ntlm = MainWindowTestAccess::ui(window)->comboBox_hash_type->findData(1000);
    const int recipe = MainWindowTestAccess::ui(window)->comboBox_hash_type->findData(4000);
    QVERIFY(ntlm >= 0 && recipe >= 0);
    MainWindowTestAccess::ui(window)->comboBox_hash_type->setCurrentIndex(ntlm);
    QVERIFY(MainWindowTestAccess::ui(window)->label_hash_recipe->isHidden());
    QVERIFY(MainWindowTestAccess::ui(window)->lineEdit_hash_recipe->isHidden());

    MainWindowTestAccess::ui(window)->comboBox_hash_type->setCurrentIndex(recipe);
    QVERIFY(!MainWindowTestAccess::ui(window)->label_hash_recipe->isHidden());
    QVERIFY(!MainWindowTestAccess::ui(window)->lineEdit_hash_recipe->isHidden());

    // The recipe reaches the command as exactly one token, spaces included,
    // and the preview quotes it for display and for the clipboard.
    MainWindowTestAccess::ui(window)->lineEdit_hash_recipe->setText(
        QStringLiteral("md5(md5(salt) . pass)"));
    MainWindowTestAccess::flushCommandPreview(window);

    const QStringList arguments = MainWindowTestAccess::generateArguments(window);
    const qsizetype flag = arguments.indexOf(QStringLiteral("--hash-recipe"));
    QVERIFY(flag >= 0);
    QCOMPARE(arguments.at(flag + 1), QStringLiteral("md5(md5(salt) . pass)"));

    // Both dialects quote with single quotes: POSIX only where the token
    // needs it, PowerShell on every token.
    const QString preview = MainWindowTestAccess::ui(window)->lineEdit_command->text();
    QVERIFY(preview.contains(QStringLiteral("'md5(md5(salt) . pass)'")));

    // Switching the type away drops the flag even though the field still
    // holds the recipe: hashcat refuses the flag for any other type.
    MainWindowTestAccess::ui(window)->comboBox_hash_type->setCurrentIndex(ntlm);
    QVERIFY(
        !MainWindowTestAccess::generateArguments(window).contains(QStringLiteral("--hash-recipe")));
}

void TestMainWindow::widgetsFlowIntoTheOptions()
{
    MainWindow window;

    MainWindowTestAccess::ui(window)->lineEdit_hashfile->setText(
        QStringLiteral("/tmp/example.hash"));
    MainWindowTestAccess::ui(window)->lineEdit_mask->setText(QStringLiteral("?d?d"));
    MainWindowTestAccess::ui(window)->checkBox_remove->setChecked(true);
    MainWindowTestAccess::ui(window)->checkBox_ignoreusername->setChecked(true);
    MainWindowTestAccess::ui(window)->checkBox_speed_only->setChecked(true);
    MainWindowTestAccess::ui(window)->checkBox_hex_wordlist->setChecked(true);
    MainWindowTestAccess::ui(window)->lineEdit_encoding_from->setText(
        QStringLiteral("iso-8859-15"));
    MainWindowTestAccess::ui(window)->lineEdit_encoding_to->setText(QStringLiteral("utf-8"));
    MainWindowTestAccess::ui(window)->lineEdit_rule_left->setText(QStringLiteral("c"));
    MainWindowTestAccess::ui(window)->lineEdit_rule_right->setText(QStringLiteral("^x"));
    MainWindowTestAccess::ui(window)->checkBox_increment->setChecked(true);
    MainWindowTestAccess::ui(window)->spinBox_increment_min->setValue(2);
    MainWindowTestAccess::ui(window)->spinBox_increment_max->setValue(8);
    MainWindowTestAccess::ui(window)->lineEdit_session->setText(QStringLiteral("job"));
    MainWindowTestAccess::ui(window)->spinBox_runtime->setValue(60);
    MainWindowTestAccess::ui(window)->lineEdit_skip->setText(QStringLiteral("100"));
    MainWindowTestAccess::ui(window)->lineEdit_limit->setText(QStringLiteral("200"));
    MainWindowTestAccess::ui(window)->checkBox_status->setChecked(true);
    MainWindowTestAccess::ui(window)->spinBox_status_timer->setValue(5);
    MainWindowTestAccess::ui(window)->checkBox_force->setChecked(true);
    MainWindowTestAccess::ui(window)->checkBox_potfile_disable->setChecked(true);
    MainWindowTestAccess::ui(window)->lineEdit_opencl_device_types->setText(QStringLiteral("1,2"));
    MainWindowTestAccess::ui(window)->checkBox_hwmon_temp_abort->setChecked(true);
    MainWindowTestAccess::ui(window)->spinBox_hwmon_temp_abort->setValue(85);

    // The feed modes and the association line: read unconditionally, because
    // a hidden field can still hold a value a session stored; a combination
    // that cannot work is the launch validation's answer, not a dropped
    // value here.
    const auto addRow = [](QListWidget *list, const QString &text) {
        auto *item = new QListWidgetItem(text, list);
        item->setCheckState(Qt::Checked);
    };
    addRow(MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets,
           QStringLiteral("/tmp/one.pcfg"));
    addRow(MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets,
           QStringLiteral("/tmp/two.pcfg"));
    MainWindowTestAccess::ui(window)->lineEdit_pcfg_scale->setText(QStringLiteral("2"));
    MainWindowTestAccess::ui(window)->lineEdit_pcfg_weights->setText(QStringLiteral("2:1"));
    MainWindowTestAccess::ui(window)->lineEdit_pcfg_extra->setText(
        QStringLiteral("omen=1  pwmin=8"));
    addRow(MainWindowTestAccess::ui(window)->listWidget_tables, QStringLiteral("/tmp/table.txt"));
    MainWindowTestAccess::ui(window)->lineEdit_table_identity->setText(QStringLiteral("1"));
    MainWindowTestAccess::ui(window)->lineEdit_table_cap->setText(QStringLiteral("4294967295"));
    MainWindowTestAccess::ui(window)->lineEdit_feed->setText(QStringLiteral("wordlist"));
    addRow(MainWindowTestAccess::ui(window)->listWidget_feed_arguments, QStringLiteral("dict.txt"));
    MainWindowTestAccess::ui(window)->lineEdit_association_settings->setText(
        QStringLiteral("phases=words,rules rules.rulemax=300"));

    // The tier 2 options.
    MainWindowTestAccess::ui(window)->checkBox_rules_concat->setChecked(true);
    MainWindowTestAccess::ui(window)->checkBox_outfile_json->setChecked(true);
    MainWindowTestAccess::ui(window)->lineEdit_cache_path->setText(QStringLiteral("/tmp/hc-cache"));

    const HashcatOptions options = MainWindowTestAccess::collectHashcatOptions(window);
    QCOMPARE(options.hashFile, QStringLiteral("/tmp/example.hash"));
    QCOMPARE(options.mask, QStringLiteral("?d?d"));
    QVERIFY(options.remove);
    QVERIFY(options.ignoreUsername);
    QVERIFY(options.speedOnly);
    QVERIFY(options.hexWordlist);
    QCOMPARE(options.encodingFrom, QStringLiteral("iso-8859-15"));
    QCOMPARE(options.encodingTo, QStringLiteral("utf-8"));
    QCOMPARE(options.ruleLeft, QStringLiteral("c"));
    QCOMPARE(options.ruleRight, QStringLiteral("^x"));
    // The increment box is checked, but straight mode offers no -i: the
    // collect gating drops the flag while the bounds still arrive - a stale
    // pair must not block the other modes.
    QVERIFY(!options.increment);
    QCOMPARE(options.incrementMin, 2);
    QCOMPARE(options.incrementMax, 8);
    QCOMPARE(options.session, QStringLiteral("job"));
    QCOMPARE(options.runtime, 60);
    QCOMPARE(options.skip, QStringLiteral("100"));
    QCOMPARE(options.limit, QStringLiteral("200"));
    QVERIFY(options.status);
    QCOMPARE(options.statusTimer, 5);
    QVERIFY(options.force);
    QVERIFY(options.potfileDisable);
    QCOMPARE(options.openclDeviceTypes, QStringLiteral("1,2"));
    QVERIFY(options.hwmonTempAbort);
    QCOMPARE(options.hwmonTempAbortCelsius, 85);
    QCOMPARE(options.pcfgRulesets,
             (QStringList{QStringLiteral("/tmp/one.pcfg"), QStringLiteral("/tmp/two.pcfg")}));
    QCOMPARE(options.pcfgScale, QStringLiteral("2"));
    QCOMPARE(options.pcfgWeights, QStringLiteral("2:1"));
    // The extra line is a settings run: whitespace separates the tokens, and
    // a run of spaces must not leave an empty one behind.
    QCOMPARE(options.pcfgExtraSettings,
             (QStringList{QStringLiteral("omen=1"), QStringLiteral("pwmin=8")}));
    QCOMPARE(options.tableFiles, QStringList{QStringLiteral("/tmp/table.txt")});
    QCOMPARE(options.tableIdentity, QStringLiteral("1"));
    QCOMPARE(options.tableCap, QStringLiteral("4294967295"));
    QCOMPARE(options.feedName, QStringLiteral("wordlist"));
    QCOMPARE(options.feedArguments, QStringList{QStringLiteral("dict.txt")});
    QCOMPARE(options.associationSettings, (QStringList{QStringLiteral("phases=words,rules"),
                                                       QStringLiteral("rules.rulemax=300")}));
    QVERIFY(options.rulesConcat);
    QVERIFY(options.outfileJson);
    QCOMPARE(options.cachePath, QStringLiteral("/tmp/hc-cache"));

    // Untouched fields keep the values the .ui file starts with
    QCOMPARE(options.outfileFormat, AppConstants::Defaults::OutfileFormat);
    QCOMPARE(options.backendDevices, AppConstants::Defaults::BackendDevices);

    // The suggested outfile never switches output on by itself
    QVERIFY(!options.outfileEnabled);

    const QStringList arguments = MainWindowTestAccess::generateArguments(window);
    QVERIFY(arguments.contains(QStringLiteral("--remove")));
    QVERIFY(arguments.contains(QStringLiteral("--username")));
    QVERIFY(arguments.contains(QStringLiteral("--speed-only")));
    QVERIFY(arguments.contains(QStringLiteral("--force")));
    QVERIFY(arguments.contains(QStringLiteral("--session")));
    QVERIFY(arguments.contains(QStringLiteral("--runtime")));
    QVERIFY(arguments.contains(QStringLiteral("--skip")));
    QVERIFY(arguments.contains(QStringLiteral("--limit")));
    QVERIFY(arguments.contains(QStringLiteral("--status")));
    QVERIFY(arguments.contains(QStringLiteral("--status-timer")));
    QVERIFY(arguments.contains(QStringLiteral("--potfile-disable")));
    QVERIFY(arguments.contains(QStringLiteral("--hex-wordlist")));
    QVERIFY(arguments.contains(QStringLiteral("--encoding-from")));
    QVERIFY(arguments.contains(QStringLiteral("--encoding-to")));
    QVERIFY(arguments.contains(QStringLiteral("--opencl-device-types")));
    QVERIFY(arguments.contains(QStringLiteral("--hwmon-temp-abort")));
    // Straight mode has no mask; it applies the left rule but has no right
    // wordlist, so the right rule is left out.
    QVERIFY(!arguments.contains(QStringLiteral("--increment")));
    QVERIFY(arguments.contains(QStringLiteral("--rule-left")));
    QVERIFY(!arguments.contains(QStringLiteral("--rule-right")));
    QVERIFY(!arguments.contains(QStringLiteral("--outfile")));

    // A row that is unchecked stays in the list and keeps its place, but is
    // not passed to hashcat - in every list, not only the wordlists.
    MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets->item(1)->setCheckState(
        Qt::Unchecked);
    MainWindowTestAccess::ui(window)->listWidget_tables->item(0)->setCheckState(Qt::Unchecked);
    MainWindowTestAccess::ui(window)->listWidget_feed_arguments->item(0)->setCheckState(
        Qt::Unchecked);
    const HashcatOptions reduced = MainWindowTestAccess::collectHashcatOptions(window);
    QCOMPARE(reduced.pcfgRulesets, QStringList{QStringLiteral("/tmp/one.pcfg")});
    QVERIFY(reduced.tableFiles.isEmpty());
    QVERIFY(reduced.feedArguments.isEmpty());
    QCOMPARE(MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets->count(), 2);
    QCOMPARE(MainWindowTestAccess::ui(window)->listWidget_tables->count(), 1);
    QCOMPARE(MainWindowTestAccess::ui(window)->listWidget_feed_arguments->count(), 1);

    // The increment widgets are hidden in the hybrid mode (12), which
    // refuses -i: a checked box a session stored there must not reach the
    // options.
    MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(
        MainWindowTestAccess::ui(window)->comboBox_attack->findData(
            static_cast<int>(AttackMode::Hybrid)));
    QCOMPARE(int(MainWindowTestAccess::collectHashcatOptions(window).attackMode),
             int(AttackMode::Hybrid));
    QVERIFY(MainWindowTestAccess::ui(window)->checkBox_increment->isChecked());
    QVERIFY(!MainWindowTestAccess::collectHashcatOptions(window).increment);
}

void TestMainWindow::statusTimerReachesTheCommandLine()
{
    MainWindow window;

    // The spin box starts at hashcat's own interval, and the value it shows is
    // the value the command line carries.
    QCOMPARE(MainWindowTestAccess::ui(window)->spinBox_status_timer->value(),
             AppConstants::Defaults::StatusTimer);

    MainWindowTestAccess::ui(window)->checkBox_status->setChecked(true);

    QStringList arguments = MainWindowTestAccess::generateArguments(window);
    QVERIFY(arguments.contains(QStringLiteral("--status")));
    QVERIFY(arguments.contains(QStringLiteral("--status-timer")));
    QCOMPARE(arguments.value(arguments.indexOf(QStringLiteral("--status-timer")) + 1),
             QString::number(AppConstants::Defaults::StatusTimer));

    // ... and the command line follows the spin box.
    MainWindowTestAccess::ui(window)->spinBox_status_timer->setValue(1);
    arguments = MainWindowTestAccess::generateArguments(window);
    QCOMPARE(arguments.value(arguments.indexOf(QStringLiteral("--status-timer")) + 1),
             QStringLiteral("1"));
}

void TestMainWindow::skipAndLimitAcceptOnlyNumbers()
{
    MainWindow window;

    QLineEdit *skip = MainWindowTestAccess::ui(window)->lineEdit_skip;
    QLineEdit *limit = MainWindowTestAccess::ui(window)->lineEdit_limit;
    QVERIFY(skip->validator() != nullptr);
    QVERIFY(limit->validator() != nullptr);

    // Typing is what the validator guards: an invalid character is dropped.
    QTest::keyClicks(skip, QStringLiteral("12a"));
    QCOMPARE(skip->text(), QStringLiteral("12"));

    QTest::keyClicks(limit, QStringLiteral("1b2"));
    QCOMPARE(limit->text(), QStringLiteral("12"));

    // Empty stays allowed - it means "not set".
    skip->clear();
    limit->clear();
    QVERIFY(skip->text().isEmpty());
    QVERIFY(limit->text().isEmpty());
}

// The PRINCE and token-mask fields are parsed by hashcat itself and were the
// only feed numbers without a widget-side range. Typing stays inside the
// feed's bounds; the launch check remains the final word.
void TestMainWindow::feedNumericFieldsHaveValidators()
{
    MainWindow window;
    auto *ui = MainWindowTestAccess::ui(window);

    const std::array<QLineEdit *, 8> fields{
        ui->lineEdit_prince_pw_min,       ui->lineEdit_prince_pw_max,
        ui->lineEdit_prince_elem_cnt_min, ui->lineEdit_prince_elem_cnt_max,
        ui->lineEdit_prince_wl_max,       ui->lineEdit_prince_kbits,
        ui->lineEdit_tokenmask_pw_min,    ui->lineEdit_tokenmask_pw_max,
    };
    for (QLineEdit *field : fields) {
        QVERIFY2(field->validator() != nullptr, qPrintable(field->objectName()));
    }

    const auto accepts = [](QLineEdit *field, const QString &text) {
        field->setText(text);
        return field->hasAcceptableInput();
    };
    QVERIFY(!accepts(ui->lineEdit_prince_pw_min, QStringLiteral("0")));
    QVERIFY(accepts(ui->lineEdit_prince_pw_min, QStringLiteral("8")));
    QVERIFY(!accepts(ui->lineEdit_prince_kbits, QStringLiteral("3")));
    QVERIFY(accepts(ui->lineEdit_prince_kbits, QStringLiteral("8")));
    QVERIFY(!accepts(ui->lineEdit_tokenmask_pw_max, QStringLiteral("257")));
    QVERIFY(accepts(ui->lineEdit_tokenmask_pw_max, QStringLiteral("256")));
    QVERIFY(accepts(ui->lineEdit_prince_wl_max, QStringLiteral("0")));
}

// -D 3, the accelerators, is gone with hashcat 8.0.0. The field only lets the
// device types 1 (CPU) and 2 (GPU) through, with the spaces around the
// numbers that hashcat's own number list accepts.
void TestMainWindow::deviceTypesAcceptOnlyTheSupportedOnes()
{
    MainWindow window;

    QLineEdit *deviceTypes = MainWindowTestAccess::ui(window)->lineEdit_opencl_device_types;
    QVERIFY(deviceTypes->validator() != nullptr);

    const auto accepts = [&deviceTypes](const QString &text) {
        deviceTypes->setText(text);
        return deviceTypes->hasAcceptableInput();
    };

    // Empty means "let hashcat decide" and stays allowed.
    QVERIFY(accepts(QString()));
    QVERIFY(accepts(QStringLiteral("1")));
    QVERIFY(accepts(QStringLiteral("2")));
    QVERIFY(accepts(QStringLiteral("1,2")));
    QVERIFY(accepts(QStringLiteral("1, 2")));

    QVERIFY(!accepts(QStringLiteral("3")));
    QVERIFY(!accepts(QStringLiteral("1,3")));
    QVERIFY(!accepts(QStringLiteral("0")));
}

void TestMainWindow::checkedWordlistsEndUpInTheCommand()
{
    MainWindow window;

    const auto add = [&window](const QString &path, Qt::CheckState state) {
        auto *item =
            new QListWidgetItem(path, MainWindowTestAccess::ui(window)->listWidget_wordlist);
        item->setCheckState(state);
    };
    add(QStringLiteral("/tmp/a.txt"), Qt::Checked);
    add(QStringLiteral("/tmp/b.txt"), Qt::Unchecked);
    add(QStringLiteral("/tmp/c.txt"), Qt::Checked);

    const HashcatOptions options = MainWindowTestAccess::collectHashcatOptions(window);
    const QStringList expected{QStringLiteral("/tmp/a.txt"), QStringLiteral("/tmp/c.txt")};
    QCOMPARE(options.wordlists, expected);

    const QStringList arguments = MainWindowTestAccess::generateArguments(window);
    QVERIFY(arguments.contains(QStringLiteral("/tmp/a.txt")));
    QVERIFY(arguments.contains(QStringLiteral("/tmp/c.txt")));
    QVERIFY(!arguments.contains(QStringLiteral("/tmp/b.txt")));
}

// A wordlist can be gone without the row changing: it was deleted, or a
// restored session names a file that is no longer there. The row has to say
// so, and the path itself must survive untouched - it is what hashcat is given
// and what a session stores.
void TestMainWindow::missingWordlistsAreMarked()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString presentPath = directory.filePath(QStringLiteral("present.txt"));
    QVERIFY(writeFile(presentPath));

    const QString missingPath = directory.filePath(QStringLiteral("missing.txt"));

    // A directory is a valid wordlist input since hashcat 8.0.0, so a row
    // naming one with a wordlist in it must not be marked as missing.
    const QString directoryPath = directory.filePath(QStringLiteral("wordlists"));
    QVERIFY(QDir().mkpath(directoryPath));
    QVERIFY(writeFile(QDir(directoryPath).filePath(QStringLiteral("words.txt"))));

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath,
                                       QStringLiteral("/nonexistent/hashcat"));
    m_fixture.startWatchdog();

    MainWindow window;
    const auto add = [&window](const QString &path) {
        auto *item =
            new QListWidgetItem(path, MainWindowTestAccess::ui(window)->listWidget_wordlist);
        item->setCheckState(Qt::Checked);
        return item;
    };
    QListWidgetItem *present = add(presentPath);
    QListWidgetItem *missing = add(missingPath);
    QListWidgetItem *wordlistDirectory = add(directoryPath);

    // A usable path shows its type: a file for the file, a folder for the
    // folder. The warning takes the icon's place once the path is gone.
    QVERIFY(!present->icon().isNull());
    QVERIFY(!wordlistDirectory->icon().isNull());
    QVERIFY(present->icon().cacheKey() != wordlistDirectory->icon().cacheKey());
    QVERIFY(present->toolTip().isEmpty());
    QVERIFY(wordlistDirectory->toolTip().isEmpty());
    QVERIFY(!missing->icon().isNull());
    QVERIFY(missing->icon().cacheKey() != present->icon().cacheKey());
    QVERIFY(missing->toolTip().contains(missingPath));

    const qint64 fileIconKey = present->icon().cacheKey();
    const qint64 warningIconKey = missing->icon().cacheKey();

    // The indicator is presentation only: text, command and session keep the
    // path.
    QCOMPARE(missing->text(), missingPath);
    QCOMPARE(MainWindowTestAccess::collectHashcatOptions(window).wordlists,
             (QStringList{presentPath, missingPath, directoryPath}));
    const QJsonObject values = WidgetStateSerializer::toJson(
        MainWindowTestAccess::stateWidgets(window), {AppConstants::Files::PreviewWidget});
    const QJsonArray items = values.value(QStringLiteral("listWidget_wordlist")).toArray();
    QCOMPARE(items.size(), 3);
    QCOMPARE(items.at(1).toObject().value(QStringLiteral("text")).toString(), missingPath);

    // A file that disappears after it was added is marked; one that comes back
    // is not.
    QVERIFY(QFile::remove(presentPath));
    QTRY_COMPARE(present->icon().cacheKey(), warningIconKey);
    QVERIFY(present->toolTip().contains(presentPath));

    QVERIFY(writeFile(presentPath));
    QTRY_COMPARE(present->icon().cacheKey(), fileIconKey);
    QVERIFY(present->toolTip().isEmpty());

    // A restored session clears the model and inserts the rows again; the
    // monitor has to attach to those rows as well.
    QJsonArray restoredWordlists;
    QJsonObject restoredWordlist;
    restoredWordlist.insert(QStringLiteral("text"), missingPath);
    restoredWordlist.insert(QStringLiteral("checked"), true);
    restoredWordlists.append(restoredWordlist);
    QJsonObject sessionValues;
    sessionValues.insert(QStringLiteral("listWidget_wordlist"), restoredWordlists);

    StateFile::Document document;
    document.status = StateFile::Status::Read;
    document.version = AppConstants::Sessions::Version;
    document.values = sessionValues;
    QVERIFY(MainWindowTestAccess::applySessionFile(window, document).isEmpty());

    QListWidget *list = MainWindowTestAccess::ui(window)->listWidget_wordlist;
    QCOMPARE(list->count(), 1);
    QListWidgetItem *restored = list->item(0);
    QCOMPARE(restored->text(), missingPath);
    QCOMPARE(restored->icon().cacheKey(), warningIconKey);
    QVERIFY(restored->toolTip().contains(missingPath));
}

// Both dialogs end in the same helper, so what it does to the list is what a
// selection does - including the check state the wordlist needs and the other
// lists must not store.
void TestMainWindow::addingPathsKeepsTheListClean()
{
    MainWindow window;

    QListWidget *wordlists = MainWindowTestAccess::ui(window)->listWidget_wordlist;
    CheckedItemList::addPaths(wordlists,
                              {QStringLiteral("/tmp/a.txt"), QString(),
                               QStringLiteral("/tmp/a.txt"), QStringLiteral("/tmp/b.txt")});
    QCOMPARE(wordlists->count(), 2);
    QCOMPARE(wordlists->item(0)->text(), QDir::toNativeSeparators(QStringLiteral("/tmp/a.txt")));
    QCOMPARE(wordlists->item(0)->checkState(), Qt::Checked);
    QCOMPARE(wordlists->item(1)->checkState(), Qt::Checked);

    // A path that is already a row is not added twice.
    CheckedItemList::addPaths(wordlists, {QStringLiteral("/tmp/a.txt")});
    QCOMPARE(wordlists->count(), 2);

    // Every list takes part in the command the same way: a new row starts
    // checked, and unchecking it keeps the row without passing it on.
    QListWidget *rulesets = MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets;
    CheckedItemList::addPaths(rulesets, {QStringLiteral("/tmp/one.pcfg")});
    QCOMPARE(rulesets->count(), 1);
    QCOMPARE(rulesets->item(0)->checkState(), Qt::Checked);

    QListWidget *tables = MainWindowTestAccess::ui(window)->listWidget_tables;
    CheckedItemList::addPaths(tables, {QStringLiteral("/tmp/table.txt")});
    QCOMPARE(tables->item(0)->checkState(), Qt::Checked);
}

// A bundled or installed ruleset is a name, not a file the dialog could
// return: the field adds it verbatim, once, and the command carries it.
void TestMainWindow::pcfgRulesetNameIsAddedFromTheField()
{
    MainWindow window;

    QLineEdit *field = MainWindowTestAccess::ui(window)->lineEdit_pcfg_ruleset_name;
    QListWidget *rulesets = MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets;

    // The field trims, but nothing else about the name is changed.
    field->setText(QStringLiteral("  hints  "));
    MainWindowTestAccess::addPcfgRulesetNameClicked(window);
    QCOMPARE(rulesets->count(), 1);
    QCOMPARE(rulesets->item(0)->text(), QStringLiteral("hints"));
    QCOMPARE(rulesets->item(0)->checkState(), Qt::Checked);
    QVERIFY(field->text().isEmpty());

    // A name that is already a row is not added twice.
    field->setText(QStringLiteral("hints"));
    MainWindowTestAccess::addPcfgRulesetNameClicked(window);
    QCOMPARE(rulesets->count(), 1);

    // An empty field adds nothing.
    field->setText(QStringLiteral("   "));
    MainWindowTestAccess::addPcfgRulesetNameClicked(window);
    QCOMPARE(rulesets->count(), 1);

    // PCFG passes the rows on unchanged; a bare name is what makes hashcat
    // look in its own pcfg folders rather than in the working directory.
    MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(3); // PCFG
    QVERIFY(MainWindowTestAccess::generateArguments(window).contains(QStringLiteral("hints")));
}

// Feed arguments are argv tokens, not paths: they keep their spelling and
// duplicates are allowed.
void TestMainWindow::feedArgumentFieldKeepsRawTokens()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    ui->lineEdit_feed_argument->setText(QStringLiteral("  a/b  "));
    ui->pushButton_add_feed_argument->click();
    QCOMPARE(ui->listWidget_feed_arguments->count(), 1);
    QCOMPARE(ui->listWidget_feed_arguments->item(0)->text(), QStringLiteral("a/b"));
    QVERIFY(ui->lineEdit_feed_argument->text().isEmpty());

    ui->lineEdit_feed_argument->setText(QStringLiteral("a/b"));
    ui->pushButton_add_feed_argument->click();
    QCOMPARE(ui->listWidget_feed_arguments->count(), 2);

    // An empty entry adds nothing and keeps what the user typed.
    ui->lineEdit_feed_argument->setText(QStringLiteral("   "));
    ui->pushButton_add_feed_argument->click();
    QCOMPARE(ui->listWidget_feed_arguments->count(), 2);
    QCOMPARE(ui->lineEdit_feed_argument->text(), QStringLiteral("   "));
}

// A wordlist folder, a ruleset folder and a table are judged by different
// rules; the rows have to show which of them hashcat can use, and have to
// recover when the missing piece arrives.
void TestMainWindow::folderPathsAreMarked()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString trained = directory.filePath(QStringLiteral("trained"));
    QVERIFY(QDir().mkpath(trained + QStringLiteral("/Grammar")));
    QVERIFY(writeFile(trained + QStringLiteral("/Grammar/grammar.txt")));

    const QString untrained = directory.filePath(QStringLiteral("untrained"));
    QVERIFY(QDir().mkpath(untrained));

    const QString tableFile = directory.filePath(QStringLiteral("table.txt"));
    QVERIFY(writeFile(tableFile));

    // A folder with a table file in it is still not a table.
    const QString tableFolder = directory.filePath(QStringLiteral("tables"));
    QVERIFY(QDir().mkpath(tableFolder));
    QVERIFY(writeFile(tableFolder + QStringLiteral("/inside.txt")));

    const QString emptyFolder = directory.filePath(QStringLiteral("empty"));
    QVERIFY(QDir().mkpath(emptyFolder));

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath,
                                       QStringLiteral("/nonexistent/hashcat"));
    m_fixture.startWatchdog();

    MainWindow window;

    MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets->addItem(trained);
    MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets->addItem(untrained);
    MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets->addItem(
        QStringLiteral("default-passwords"));
    MainWindowTestAccess::ui(window)->listWidget_tables->addItem(tableFile);
    MainWindowTestAccess::ui(window)->listWidget_tables->addItem(tableFolder);
    auto *empty =
        new QListWidgetItem(emptyFolder, MainWindowTestAccess::ui(window)->listWidget_wordlist);
    empty->setCheckState(Qt::Checked);

    const auto row = [](QListWidget *list, const QString &text) -> QListWidgetItem * {
        const QList<QListWidgetItem *> matches = list->findItems(text, Qt::MatchExactly);
        return matches.isEmpty() ? nullptr : matches.first();
    };

    QListWidget *pcfg = MainWindowTestAccess::ui(window)->listWidget_pcfg_rulesets;
    QListWidget *tables = MainWindowTestAccess::ui(window)->listWidget_tables;

    QVERIFY(row(pcfg, trained));
    QVERIFY(!row(pcfg, trained)->icon().isNull());
    QVERIFY(row(pcfg, trained)->toolTip().isEmpty());
    const qint64 folderIconKey = row(pcfg, trained)->icon().cacheKey();

    QVERIFY(!row(pcfg, untrained)->icon().isNull());
    QVERIFY(row(pcfg, untrained)->icon().cacheKey() != folderIconKey);
    QVERIFY(row(pcfg, untrained)->toolTip().contains(QStringLiteral("Grammar/grammar.txt")));
    const qint64 warningIconKey = row(pcfg, untrained)->icon().cacheKey();

    // A bundled name is resolved by hashcat, so the GUI must not call it
    // missing - and it has no file or folder to show a type for.
    QVERIFY(row(pcfg, QStringLiteral("default-passwords"))->icon().isNull());
    QVERIFY(row(pcfg, QStringLiteral("default-passwords"))->toolTip().isEmpty());

    // A table is a file: it shows the file icon, and a folder is marked as
    // unusable whatever it holds.
    QVERIFY(!row(tables, tableFile)->icon().isNull());
    QVERIFY(row(tables, tableFile)->icon().cacheKey() != folderIconKey);
    QVERIFY(row(tables, tableFile)->toolTip().isEmpty());
    QVERIFY(!row(tables, tableFolder)->icon().isNull());
    QCOMPARE(row(tables, tableFolder)->icon().cacheKey(), warningIconKey);
    QVERIFY(row(tables, tableFolder)->toolTip().contains(QStringLiteral("must be a file")));

    QVERIFY(!empty->icon().isNull());
    QCOMPARE(empty->icon().cacheKey(), warningIconKey);
    QVERIFY(empty->toolTip().contains(QStringLiteral("no wordlists")));

    // The grammar arriving later turns the warning back into the folder the
    // row names.
    QVERIFY(QDir().mkpath(untrained + QStringLiteral("/Grammar")));
    QVERIFY(writeFile(untrained + QStringLiteral("/Grammar/grammar.txt")));
    QTRY_COMPARE(row(pcfg, untrained)->icon().cacheKey(), folderIconKey);
    QVERIFY(row(pcfg, untrained)->toolTip().isEmpty());
}

void TestMainWindow::hashTypeComesFromTheItemData()
{
    MainWindow window;

    // The real list comes from hashcat at runtime; inserting it by hand keeps
    // this test independent of the stub below.
    MainWindowTestAccess::ui(window)->comboBox_hash_type->clear();
    MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QStringLiteral("1000 | NTLM"),
                                                                  1000);
    MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    MainWindowTestAccess::ui(window)->comboBox_hash_type->setCurrentIndex(0);

    QCOMPARE(MainWindowTestAccess::collectHashcatOptions(window).hashType, 1000);
    const QStringList withHashType{"--hash-type", "1000", "--attack-mode", "0"};
    QCOMPARE(MainWindowTestAccess::generateArguments(window), withHashType);

    // Nothing selected - the state before the query finished - must leave -m
    // out instead of silently asking for hash type 0
    MainWindowTestAccess::ui(window)->comboBox_hash_type->clear();
    QCOMPARE(MainWindowTestAccess::collectHashcatOptions(window).hashType, -1);
    const QStringList withoutHashType{"--attack-mode", "0"};
    QCOMPARE(MainWindowTestAccess::generateArguments(window), withoutHashType);
}

// Unlike the tests above it spins the event loop while the async query runs;
// init()/cleanup() have taken care of the settings, so it is free to run in
// any position.
void TestMainWindow::hashTypesAreFilledFromHashcat()
{
    const QString stub = TestEnvironment::writeHashcatStub(
        QStringLiteral("stub-hashcat"), R"({"0":{"name":"MD5"},"1000":{"name":"NTLM"}})");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    // Same contract as the helper utils tests: on Linux the stub has to exist
    QVERIFY2(!stub.isEmpty(), "the shell stub could not be written");
#endif

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stub);

    m_fixture.startWatchdog();

    MainWindow window;

    // The query runs off-thread; until the event loop delivers its result the
    // combo stays parked in the state the first reload put it in.
    QVERIFY(!MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip(),
             QStringLiteral("Updating…"));

    // The actions that build or run a command from the list wait for it too,
    // and say why while they do.
    QVERIFY(!MainWindowTestAccess::ui(window)->pushButton_start->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->pushButton_copy_clipboard->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->actionCopyPowerShellScript->isEnabled());
    QVERIFY(!MainWindowTestAccess::ui(window)->actionPotfileCheck->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->pushButton_start->toolTip().contains(
        QStringLiteral("hash type list")));

    // Wait at least as long as the query's own deadline: giving up earlier
    // would fail the test while hashcat could still have answered
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() > 0,
                             AppConstants::Hashcat::QueryTimeoutMs);

    // Auto-detect is the permanent first entry and the working default.
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 3);
    QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->pushButton_start->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->pushButton_copy_clipboard->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->actionCopyPowerShellScript->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->actionPotfileCheck->isEnabled());
    QCOMPARE(MainWindowTestAccess::ui(window)->pushButton_start->toolTip(),
             QStringLiteral("Run hashcat in a terminal with these options. (Ctrl+Return)"));
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip(),
             MainWindowTestAccess::hashTypeBaseToolTip(window));
    // Comparing against the member alone would also pass if both were empty;
    // pin that the restored tooltip really carries the explanatory content.
    QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip().contains(
        QStringLiteral("Auto-detect")));

    // Auto-detect comes first, then the ids in QMap key order as item data.
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(0).toInt(),
             AppConstants::Hashcat::AutoDetectHashType);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(1).toUInt(), 0U);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(2).toUInt(), 1000U);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->currentIndex(), 0);

    // The default asks hashcat to autodetect, so no -m is emitted.
    const QStringList arguments = MainWindowTestAccess::generateArguments(window);
    QVERIFY(!arguments.contains(QStringLiteral("--hash-type")));
    QVERIFY(!arguments.contains(QStringLiteral("-m")));
}

// A session that names a hash type while the list is still loading must not
// offer Start or a copy based on the empty combo: the actions stay blocked
// until the list has arrived and the type is applied.
void TestMainWindow::actionsWaitForThePendingHashType()
{
    const QString stub = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-slow"),
        "#!/bin/sh\n"
        "sleep 0.3\n"
        "printf '{\"0\":{\"name\":\"MD5\"},\"1000\":{\"name\":\"NTLM\"}}'\n");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stub.isEmpty(), "the shell stub could not be written");
#endif
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stub);

    QJsonObject values;
    values.insert(QStringLiteral("comboBox_hash_type"), 1000);
    QVERIFY(QDir().mkpath(QFileInfo(StateFile::sessionFilePath()).absolutePath()));
    QVERIFY(StateFile::write(StateFile::sessionFilePath(), AppConstants::FileSections::Session,
                             AppConstants::Sessions::Version, values, nullptr));

    m_fixture.startWatchdog();
    MainWindow window;
    window.restoreSession();

    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    QVERIFY(!ui->pushButton_start->isEnabled());
    QVERIFY(!ui->pushButton_copy_clipboard->isEnabled());
    QVERIFY(!ui->actionCopyPowerShellScript->isEnabled());
    QVERIFY(!ui->actionPotfileCheck->isEnabled());

    QTRY_COMPARE_WITH_TIMEOUT(ui->comboBox_hash_type->currentData().toInt(), 1000,
                              AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::pendingHashTypeId(window), -1);

    QVERIFY(ui->pushButton_start->isEnabled());
    QVERIFY(ui->pushButton_copy_clipboard->isEnabled());
    QVERIFY(ui->actionCopyPowerShellScript->isEnabled());
    QVERIFY(ui->actionPotfileCheck->isEnabled());

    const QStringList arguments = MainWindowTestAccess::generateArguments(window);
    const qsizetype hashType = arguments.indexOf(QStringLiteral("--hash-type"));
    QVERIFY(hashType >= 0);
    QCOMPARE(arguments.value(hashType + 1), QStringLiteral("1000"));
}

// Every failure path owes the user the state the success path leaves behind:
// the combo back under their control, no "Updating…" left on it, a tooltip
// that says why it is empty, and no hash type in it. Two ways for hashcat to
// not answer, both real.
void TestMainWindow::failedQueryReenablesTheHashTypeCombo_data()
{
    QTest::addColumn<QByteArray>("script");

    QTest::newRow("non-zero exit") << QByteArray("#!/bin/sh\n"
                                                 "printf 'no such option\\n' >&2\n"
                                                 "exit 1\n");
    QTest::newRow("garbage output") << QByteArray("#!/bin/sh\n"
                                                  "printf 'this is not json at all\\n'\n"
                                                  "exit 0\n");
}

void TestMainWindow::failedQueryReenablesTheHashTypeCombo()
{
    QFETCH(QByteArray, script);

    const QString stub =
        TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-fails"), script);
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stub.isEmpty(), "the shell stub could not be written");
#endif

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stub);

    // The failure raises a modal warning; the watchdog closes it so the
    // assertions below get their turn (and the run cannot hang either way).
    m_fixture.startWatchdog();

    MainWindow window;

    // The query starts out exactly like the successful one: parked on the
    // reply, with the tooltip that says so.
    QVERIFY(!MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip(),
             QStringLiteral("Updating…"));

    // ... and when the reply turns out to be unusable, the combo comes back
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled(),
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(
        MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip(),
        QStringLiteral("The hash types could not be loaded. Check the hashcat path in Settings."));
    // A failed first load leaves only the permanent Auto-detect entry.
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 1);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(0).toInt(),
             AppConstants::Hashcat::AutoDetectHashType);

    // The actions that waited for the list come back with their own tooltip,
    // not the busy one: Auto-detect is usable again.
    QVERIFY(MainWindowTestAccess::ui(window)->pushButton_start->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->pushButton_copy_clipboard->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->actionCopyPowerShellScript->isEnabled());
    QVERIFY(MainWindowTestAccess::ui(window)->actionPotfileCheck->isEnabled());
    QCOMPARE(MainWindowTestAccess::ui(window)->pushButton_start->toolTip(),
             QStringLiteral("Run hashcat in a terminal with these options. (Ctrl+Return)"));
}

// The failure box carries hashcat's stderr verbatim: markup-like text in it
// is diagnostic content, not HTML to interpret.
void TestMainWindow::failedQueryShowsTheStderrLiterally()
{
    const QString stub = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-markup-stderr"), "#!/bin/sh\n"
                                                      "printf 'usage: <b>hashfile</b>\\n' >&2\n"
                                                      "exit 1\n");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stub.isEmpty(), "the shell stub could not be written");
#endif
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stub);

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    MainWindow window;
    QTRY_VERIFY_WITH_TIMEOUT(recorder.messageBoxSeen, AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(recorder.title, QStringLiteral("Failed to load hash types"));
    QCOMPARE(recorder.textFormat, Qt::PlainText);
    QVERIFY(recorder.text.contains(QStringLiteral("usage: <b>hashfile</b>")));
}

// An unparsable reply from the same binary must not throw away a list that
// was already loaded successfully: the IDs still belong to this binary.
void TestMainWindow::failedQueryKeepsThePreviousListOnTheSameBinary()
{
    const QString stub =
        TestEnvironment::writeHashcatStub(QStringLiteral("stub-hashcat-then-broken"),
                                          R"({"0":{"name":"MD5"},"1000":{"name":"NTLM"}})");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stub.isEmpty(), "the shell stub could not be written");
#endif
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stub);

    MainWindow window;
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 3,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(2).toUInt(), 1000U);

    // Make the same path fail to produce JSON, then re-query it.
    QVERIFY(!TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-then-broken"),
                                             "#!/bin/sh\n"
                                             "printf 'this is not json at all\\n'\n"
                                             "exit 0\n",
                                             QFileInfo(stub).absolutePath())
                 .isEmpty());
    m_fixture.startWatchdog();
    MainWindowTestAccess::reloadHashTypes(window);

    QTRY_VERIFY_WITH_TIMEOUT(
        MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip()
            == QStringLiteral("The hash types could not be refreshed; showing the previous list."),
        AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 3);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(2).toUInt(), 1000U);

    // Repair the binary at the same path. Accepting Settings again must retry
    // even though the old list was kept: this is the only retry the UI offers.
    m_fixture.stopWatchdog();
    QVERIFY(!TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-then-broken"),
                                             "#!/bin/sh\n"
                                             "printf "
                                             "'{\"0\":{\"name\":\"MD5\"},\"1000\":{\"name\":"
                                             "\"NTLM\"},\"1400\":{\"name\":\"SHA2-256\"}}\\n'\n"
                                             "exit 0\n",
                                             QFileInfo(stub).absolutePath())
                 .isEmpty());
    TestEnvironment::ModalRecorder recorder;
    recorder.saveSettingsDialog = true;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&window, "settingsTriggered"));
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 4,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip(),
             MainWindowTestAccess::hashTypeBaseToolTip(window));
}

// Accepting Settings again with the same binary leaves the list and the
// selection alone; a changed binary re-runs the query and replaces the list
// with the modes that binary reports.
void TestMainWindow::changingTheBinaryReRunsTheQuery()
{
    const QString stubA =
        TestEnvironment::writeHashcatStub(QStringLiteral("stub-hashcat-settings-a"),
                                          R"({"0":{"name":"MD5"},"1000":{"name":"NTLM"}})");
    // The survival stub keeps a lower id than NTLM so index 0 is not NTLM
    // before Auto-detect exists: a buggy reset to index 0 must fail the test.
    const QString stubB =
        TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-settings-b"),
                                        "#!/bin/sh\n"
                                        "printf "
                                        "'{\"0\":{\"name\":\"MD5\"},\"1000\":{\"name\":\"NTLM\"},"
                                        "\"1400\":{\"name\":\"SHA2-256\"}}\\n'\n"
                                        "exit 0\n");
    const QString stubC =
        TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-settings-c"),
                                        "#!/bin/sh\n"
                                        "printf '{\"1400\":{\"name\":\"SHA2-256\"}}\\n'\n"
                                        "exit 0\n");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stubA.isEmpty() && !stubB.isEmpty() && !stubC.isEmpty(),
             "the shell stubs could not be written");
#endif

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubA);

    MainWindow window;
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 3,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->currentIndex(), 0);
    const int ntlm = MainWindowTestAccess::ui(window)->comboBox_hash_type->findData(1000);
    QVERIFY(ntlm >= 0);
    MainWindowTestAccess::ui(window)->comboBox_hash_type->setCurrentIndex(ntlm);

    // The dialog takes its values from the settings, so the path is set
    // before it opens; the recorder saves it, which is what a user pressing
    // Save does.
    TestEnvironment::ModalRecorder recorder;
    recorder.saveSettingsDialog = true;
    recorder.start();

    // Same path: no new query, so the list and the selection stay as they
    // are. A re-query would clear the combo and disable it synchronously.
    QVERIFY(QMetaObject::invokeMethod(&window, "settingsTriggered"));
    QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip(),
             MainWindowTestAccess::hashTypeBaseToolTip(window));
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 3);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->currentData().toInt(), 1000);

    // Changed binary that also knows NTLM: the selection must survive.
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubB);
    QVERIFY(QMetaObject::invokeMethod(&window, "settingsTriggered"));
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 4,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->currentData().toInt(), 1000);
    QVERIFY(!recorder.messageBoxSeen);

    // Changed binary that does not know NTLM: fall back to Auto-detect and
    // say why (the recorder closes the warning).
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubC);
    QVERIFY(QMetaObject::invokeMethod(&window, "settingsTriggered"));
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 2,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->currentIndex(), 0);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(0).toInt(),
             AppConstants::Hashcat::AutoDetectHashType);
    QVERIFY(recorder.messageBoxSeen);
}

// A query an earlier init started belongs to a binary the list no longer
// comes from. The reload that supersedes it kills its process, so its reply
// can neither replace the newer list nor fill the combo after the path was
// cleared. The first stub holds its answer behind a gate and reports its pid,
// so the test can prove the process died before the gate ever opens.
void TestMainWindow::staleQueryDoesNotReplaceTheNewerList_data()
{
    QTest::addColumn<bool>("clearPath");

    QTest::newRow("changed binary") << false;
    QTest::newRow("cleared path") << true;
}

void TestMainWindow::staleQueryDoesNotReplaceTheNewerList()
{
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QFETCH(bool, clearPath);

    QTemporaryDir release;
    QVERIFY(release.isValid());
    const QString releaseFile = release.filePath(QStringLiteral("release"));
    const QString markerFile = release.filePath(QStringLiteral("answered"));
    const QString pidFile = release.filePath(QStringLiteral("slow.pid"));

    QByteArray slowScript = "#!/bin/sh\n"
                            "echo $$ > '";
    slowScript += pidFile.toUtf8();
    slowScript += "'\n"
                  "while [ ! -e '";
    slowScript += releaseFile.toUtf8();
    slowScript += "' ]; do sleep 0.05; done\n"
                  "printf '{\"1000\":{\"name\":\"NTLM\"}}\\n'\n"
                  "printf done > '";
    slowScript += markerFile.toUtf8();
    slowScript += "'\n"
                  "exit 0\n";

    const QString slowStub =
        TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-stale"), slowScript);
    const QString fastStub = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-current"), "#!/bin/sh\n"
                                                "printf '{\"1400\":{\"name\":\"SHA2-256\"}}\\n'\n"
                                                "exit 0\n");
    QVERIFY2(!slowStub.isEmpty() && !fastStub.isEmpty(), "the shell stubs could not be written");

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, slowStub);

    MainWindow window;

    // The first query is still on its way; it is the one that would answer
    // last. The stub writes its pid before waiting, so the test can observe
    // the process itself.
    QVERIFY(!MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(pidFile).size() > 0, AppConstants::Hashcat::QueryTimeoutMs);
    QFile pidReader(pidFile);
    QVERIFY(pidReader.open(QIODevice::ReadOnly));
    const qint64 slowPid = pidReader.readAll().trimmed().toLongLong();
    QVERIFY(slowPid > 0);

    // A second reload supersedes it before the stub has answered - and kills
    // its process instead of leaving it running to the query timeout.
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath,
                                       clearPath ? QString() : fastStub);
    MainWindowTestAccess::reloadHashTypes(window);
    QTRY_VERIFY_WITH_TIMEOUT(::kill(static_cast<pid_t>(slowPid), 0) != 0,
                             AppConstants::Hashcat::QueryTimeoutMs);

    if (clearPath) {
        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 1);
        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(0).toInt(),
                 AppConstants::Hashcat::AutoDetectHashType);
        QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
        QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip().contains(
            QStringLiteral("Settings")));
    } else {
        QTRY_COMPARE_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 2,
                                  AppConstants::Hashcat::QueryTimeoutMs);
        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(1).toUInt(), 1400U);
    }

    // Open the gate the stale query waited on: the process is dead, so the
    // marker is never written and the stale reply cannot reach the combo.
    QFile releaseFlag(releaseFile);
    QVERIFY(releaseFlag.open(QIODevice::WriteOnly));
    releaseFlag.close();
    QTest::qWait(200);
    QVERIFY(!QFile::exists(markerFile));

    // The current list is still the newer one - or still just Auto-detect
    // after the path was cleared.
    if (clearPath) {
        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 1);
        QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
        QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->toolTip().contains(
            QStringLiteral("Settings")));
    } else {
        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 2);
        QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(1).toUInt(), 1400U);
        QVERIFY(MainWindowTestAccess::ui(window)->comboBox_hash_type->isEnabled());
    }
#endif
}

// The suggestion may follow the hash file name only as long as nobody else
// has put something in the outfile field: what the user typed has to survive
// every later hash file edit, and an empty field is nobody's value at all.
void TestMainWindow::outfileSuggestionFollowsUntilTheUserTakesOver()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString first = directory.filePath(QStringLiteral("first.hash"));
    const QString second = directory.filePath(QStringLiteral("second.hash"));
    const QString third = directory.filePath(QStringLiteral("third.hash"));
    const QString fourth = directory.filePath(QStringLiteral("fourth.hash"));
    QVERIFY(writeFile(first));
    QVERIFY(writeFile(second));
    QVERIFY(writeFile(third));
    QVERIFY(writeFile(fourth));

    MainWindow window;
    QLineEdit *hashFile = MainWindowTestAccess::ui(window)->lineEdit_hashfile;
    QLineEdit *outfile = MainWindowTestAccess::ui(window)->lineEdit_outfile;
    QVERIFY(outfile->text().isEmpty());

    hashFile->setText(first);
    QCOMPARE(outfile->text(), first + QStringLiteral(".out"));

    // still our own suggestion, so it keeps following
    hashFile->setText(second);
    QCOMPARE(outfile->text(), second + QStringLiteral(".out"));

    // the user takes ownership - from here on the field is left alone
    outfile->setText(QStringLiteral("/tmp/mine.txt"));
    hashFile->setText(third);
    QCOMPARE(outfile->text(), QStringLiteral("/tmp/mine.txt"));

    // an empty field is nobody's value, so suggesting starts afresh
    outfile->clear();
    hashFile->setText(fourth);
    QCOMPARE(outfile->text(), fourth + QStringLiteral(".out"));

    // A literal hash is not a path, even when it contains '/': no suggestion,
    // and a previous suggestion is cleared instead of following the hash text.
    hashFile->setText(QStringLiteral("$2b$12$LQv3c1yqBWVHxkd0LHAkCOYz6TtxMQJqhN8/"
                                     "LewdBPj4J/HS.iK8i"));
    QVERIFY(outfile->text().isEmpty());
}

// The move buttons are a no-op with nothing current - or with nothing there at
// all - instead of a walk through takeItem(-1).
void TestMainWindow::wordlistMoveSurvivesAMissingSelection()
{
    MainWindow window;
    QListWidget *list = MainWindowTestAccess::ui(window)->listWidget_wordlist;
    QToolButton *up = MainWindowTestAccess::ui(window)->toolButton_wordlist_move_up;
    QToolButton *down = MainWindowTestAccess::ui(window)->toolButton_wordlist_move_down;

    new QListWidgetItem(QStringLiteral("b.txt"), list);
    new QListWidgetItem(QStringLiteral("a.txt"), list);
    QCOMPARE(list->currentRow(), -1);
    up->setEnabled(true);
    down->setEnabled(true);

    const auto texts = [list] {
        QStringList result;
        for (int i = 0; i < list->count(); ++i) {
            result << list->item(i)->text();
        }
        return result;
    };
    const QStringList before{QStringLiteral("b.txt"), QStringLiteral("a.txt")};

    up->click();
    QCOMPARE(texts(), before);
    QCOMPARE(list->currentRow(), -1);

    down->click();
    QCOMPARE(texts(), before);
    QCOMPARE(list->currentRow(), -1);

    // an empty list is the same no-op
    list->clear();
    up->click();
    down->click();
    QCOMPARE(list->count(), 0);
}

// The table list gained the same inline reorder buttons as PCFG and feed:
// table order matters (with cap set the first replacements per source win), so
// the buttons must move the current row and stay a no-op without a selection.
void TestMainWindow::tableMoveButtonsReorderRows()
{
    MainWindow window;
    QListWidget *list = MainWindowTestAccess::ui(window)->listWidget_tables;
    QToolButton *up = MainWindowTestAccess::ui(window)->toolButton_table_up;
    QToolButton *down = MainWindowTestAccess::ui(window)->toolButton_table_down;

    new QListWidgetItem(QStringLiteral("a.table"), list);
    new QListWidgetItem(QStringLiteral("b.table"), list);

    const auto texts = [list] {
        QStringList result;
        for (int i = 0; i < list->count(); ++i) {
            result << list->item(i)->text();
        }
        return result;
    };

    // Click the buttons themselves so the connect() wiring is exercised, not
    // just the slots. No current row: both directions are a no-op.
    QCOMPARE(list->currentRow(), -1);
    up->click();
    down->click();
    QCOMPARE(texts(), (QStringList{QStringLiteral("a.table"), QStringLiteral("b.table")}));

    // Move the second row up, then back down.
    list->setCurrentRow(1);
    up->click();
    QCOMPARE(texts(), (QStringList{QStringLiteral("b.table"), QStringLiteral("a.table")}));
    QCOMPARE(list->currentRow(), 0);
    down->click();
    QCOMPARE(texts(), (QStringList{QStringLiteral("a.table"), QStringLiteral("b.table")}));
    QCOMPARE(list->currentRow(), 1);
}

// The defaults the code documents and the defaults the .ui files bake in are
// two sources of the same truth; a widget that drifts from its constant makes
// the reset and the fresh window disagree.
void TestMainWindow::theDefaultsMatchTheUiFiles()
{
    MainWindow window;
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_outfile_format->text(),
             QString(AppConstants::Defaults::OutfileFormat));
    QCOMPARE(MainWindowTestAccess::ui(window)->lineEdit_backend_devices->text(),
             QString(AppConstants::Defaults::BackendDevices));
    QCOMPARE(MainWindowTestAccess::ui(window)->spinBox_runtime->value(),
             AppConstants::Defaults::Runtime);
    QCOMPARE(MainWindowTestAccess::ui(window)->spinBox_status_timer->value(),
             AppConstants::Defaults::StatusTimer);
    QCOMPARE(MainWindowTestAccess::ui(window)->spinBox_hwmon_temp_abort->value(),
             AppConstants::Defaults::HwmonTempAbort);
    QCOMPARE(MainWindowTestAccess::ui(window)->spinBox_increment_min->value(),
             AppConstants::Defaults::IncrementMin);
    QCOMPARE(MainWindowTestAccess::ui(window)->spinBox_increment_max->value(),
             AppConstants::Defaults::IncrementMax);
    QCOMPARE(MainWindowTestAccess::ui(window)->spinBox_generate_rules->value(),
             AppConstants::Defaults::GenerateRules);
}

// A mode switch is not a bulk write: the mode view's apply() only shows,
// hides and enables, so the explicit refresh in updateViewAttackMode is the
// one rebuild.
void TestMainWindow::switchingTheAttackModeRebuildsThePreviewOnce()
{
    MainWindow window;
    const int before = MainWindowTestAccess::previewRebuilds(window);
    MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(1);
    QCOMPARE(MainWindowTestAccess::previewRebuilds(window) - before, 1);
}

// The list owners are gone before delete ui; rows in every list make the model
// reset fire. ASan is the real proof.
void TestMainWindow::destroyingTheWindowWithListRowsIsSafe()
{
    auto window = std::make_unique<MainWindow>();
    Ui::MainWindow *ui = MainWindowTestAccess::ui(*window);
    CheckedItemList::addPaths(ui->listWidget_wordlist, {QStringLiteral("/tmp/a.txt")});
    CheckedItemList::addPaths(ui->listWidget_pcfg_rulesets, {QStringLiteral("default-passwords")});
    CheckedItemList::addPaths(ui->listWidget_tables, {QStringLiteral("/tmp/t.table")});
    CheckedItemList::addPaths(ui->listWidget_feed_arguments, {QStringLiteral("arg")});

    // The rows have to exist for the destruction to exercise the teardown.
    QCOMPARE(ui->listWidget_wordlist->count(), 1);
    QCOMPARE(ui->listWidget_pcfg_rulesets->count(), 1);
    QCOMPARE(ui->listWidget_tables->count(), 1);
    QCOMPARE(ui->listWidget_feed_arguments->count(), 1);

    window.reset();
}

// A settings change that reloads the hash types must not touch the attack
// combo: refilling it would silently reset the mode to Straight.
void TestMainWindow::changingTheBinaryKeepsTheAttackMode()
{
    const QString stubA = TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-mode-a"),
                                                          "#!/bin/sh\n"
                                                          "printf '{\"0\":{\"name\":\"MD5\"}}\\n'\n"
                                                          "exit 0\n");
    const QString stubB = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-mode-b"), "#!/bin/sh\n"
                                               "printf '{\"1400\":{\"name\":\"SHA2-256\"}}\\n'\n"
                                               "exit 0\n");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stubA.isEmpty() && !stubB.isEmpty(), "the shell stubs could not be written");
#endif

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubA);

    MainWindow window;
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 2,
                             AppConstants::Hashcat::QueryTimeoutMs);
    MainWindowTestAccess::ui(window)->comboBox_attack->setCurrentIndex(2); // brute-force
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_attack->currentData().toInt(),
             static_cast<int>(AttackMode::BruteForce));

    TestEnvironment::ModalRecorder recorder;
    recorder.saveSettingsDialog = true;
    recorder.start();

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubB);
    QVERIFY(QMetaObject::invokeMethod(&window, "settingsTriggered"));

    // The hash-type list is replaced - the selection resets, expected because
    // the new binary may not offer the selected id - but the mode stays. Wait
    // for the new id, not the count: both lists hold Auto-detect plus one real
    // entry.
    QTRY_VERIFY_WITH_TIMEOUT(
        MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(1).toUInt() == 1400U,
        AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_attack->currentData().toInt(),
             static_cast<int>(AttackMode::BruteForce));
}

// An import that changes the binary re-runs the hash-type query, exactly as
// a save from the settings dialog does; the old list must not stay on screen.
void TestMainWindow::importingSettingsReRunsTheQueryWhenTheBinaryChanged()
{
    const QString stubA = TestEnvironment::writeHashcatStub(
        QStringLiteral("stub-hashcat-import-a"), R"({"0":{"name":"MD5"},"1000":{"name":"NTLM"}})");
    const QString stubB = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-import-b"), "#!/bin/sh\n"
                                                 "printf '{\"1400\":{\"name\":\"SHA2-256\"}}\\n'\n"
                                                 "exit 0\n");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stubA.isEmpty() && !stubB.isEmpty(), "the shell stubs could not be written");
#endif

    const QString file =
        TestEnvironment::scratchDir().filePath(QStringLiteral("import-binary.json"));
    QJsonObject values;
    values.insert(QStringLiteral("hashcatPath"), stubB);
    QVERIFY(StateFile::write(file, AppConstants::FileSections::Settings,
                             AppConstants::Settings::Version, values, nullptr));

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubA);

    MainWindow window;
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 3,
                             AppConstants::Hashcat::QueryTimeoutMs);

    TestEnvironment::ModalRecorder recorder;
    recorder.pickFile = file;
    recorder.saveSettingsDialog = true;
    recorder.start();

    QVERIFY(QMetaObject::invokeMethod(&window, "importSettingsTriggered"));

    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 2,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(1).toUInt(), 1400U);
}

// Typed text settles on a short timer; a check box rebuilds at once.
void TestMainWindow::textEditsDebounceButTogglesAreImmediate()
{
    // A configured path keeps the constructor from queuing the settings
    // dialog; QTRY spins the event loop and would open it.
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath,
                                       QStringLiteral("/nonexistent/hashcat"));

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    const auto rebuilds = [&window] { return MainWindowTestAccess::previewRebuilds(window); };

    const int start = rebuilds();
    ui->lineEdit_session->setText(QStringLiteral("a"));
    ui->lineEdit_session->setText(QStringLiteral("ab"));
    QCOMPARE(rebuilds(), start);
    QTRY_COMPARE(rebuilds(), start + 1);

    const int afterText = rebuilds();
    ui->checkBox_force->setChecked(true);
    QCOMPARE(rebuilds(), afterText + 1);
}

// The command wiring reads the same registry as the serializer: every command
// widget has to reach the preview, except the preview itself, the two staging
// fields and the attack combo's own slot.
void TestMainWindow::everyCommandWidgetReachesThePreview()
{
    // A configured path keeps the constructor from queuing the settings
    // dialog; QTRY spins the event loop below.
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath,
                                       QStringLiteral("/nonexistent/hashcat"));

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    // The hash combo is filled asynchronously in the application; fill it by
    // hand so its index connection is testable without a query.
    ui->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    ui->comboBox_hash_type->addItem(QStringLiteral("1000 | NTLM"), 1000);

    const StateWidgetLists widgets = MainWindowTestAccess::stateWidgets(window);
    const auto rebuilds = [&window] { return MainWindowTestAccess::previewRebuilds(window); };
    int touched = 0;

    for (QLineEdit *edit : widgets.lineEdits) {
        if (edit == ui->lineEdit_command || edit == ui->lineEdit_feed_argument
            || edit == ui->lineEdit_pcfg_ruleset_name) {
            continue;
        }
        const int before = rebuilds();
        edit->setText(edit->text() + QStringLiteral("x"));
        // Wait for the real timer; a flush would hide a missing connection.
        QTRY_COMPARE_WITH_TIMEOUT(rebuilds(), before + 1, 2000);
        ++touched;
    }
    for (QCheckBox *checkBox : widgets.checkBoxes) {
        const int before = rebuilds();
        checkBox->setChecked(!checkBox->isChecked());
        QVERIFY2(rebuilds() > before, qPrintable(checkBox->objectName()));
        ++touched;
    }
    for (QRadioButton *radioButton : widgets.radioButtons) {
        const int before = rebuilds();
        if (radioButton->isChecked()) {
            // An auto-exclusive radio cannot be unchecked programmatically:
            // check the other side of its group instead.
            const auto buttons = radioButton->group()->buttons();
            for (QAbstractButton *other : buttons) {
                if (other != radioButton) {
                    other->setChecked(true);
                    break;
                }
            }
        } else {
            radioButton->setChecked(true);
        }
        QVERIFY2(rebuilds() > before, qPrintable(radioButton->objectName()));
        ++touched;
    }
    for (QSpinBox *spinBox : widgets.spinBoxes) {
        const int before = rebuilds();
        spinBox->setValue(spinBox->value() == spinBox->maximum() ? spinBox->value() - 1
                                                                 : spinBox->value() + 1);
        QVERIFY2(rebuilds() > before, qPrintable(spinBox->objectName()));
        ++touched;
    }
    for (QComboBox *comboBox : widgets.comboBoxes) {
        const int before = rebuilds();
        comboBox->setCurrentIndex(comboBox->currentIndex() == 0 ? 1 : 0);
        if (comboBox == ui->comboBox_attack) {
            // Its own slot refreshes the preview exactly once.
            QCOMPARE(rebuilds() - before, 1);
        } else {
            QVERIFY2(rebuilds() > before, qPrintable(comboBox->objectName()));
        }
        ++touched;
    }

    // 57 line edits, 29 checkboxes, 2 radios, 6 spin boxes, 2 combos.
    QCOMPARE(touched, 96);
}

// One owner per connection: a single list row event rebuilds the preview
// exactly once. The controller's changed() signal must not reach
// commandChanged() through two connections.
void TestMainWindow::listRowEventsRebuildThePreviewOnce()
{
    MainWindow window;
    QListWidget *list = MainWindowTestAccess::ui(window)->listWidget_wordlist;

    // A bare insert: one rowsInserted event.
    const int beforeInsert = MainWindowTestAccess::previewRebuilds(window);
    list->addItem(QStringLiteral("/tmp/a.txt"));
    QCOMPARE(MainWindowTestAccess::previewRebuilds(window) - beforeInsert, 1);

    // A check-state change: one itemChanged event.
    const int beforeCheck = MainWindowTestAccess::previewRebuilds(window);
    list->item(0)->setCheckState(Qt::Checked);
    QCOMPARE(MainWindowTestAccess::previewRebuilds(window) - beforeCheck, 1);

    // A removal: one rowsRemoved event.
    const int beforeRemove = MainWindowTestAccess::previewRebuilds(window);
    delete list->takeItem(0);
    QCOMPARE(MainWindowTestAccess::previewRebuilds(window) - beforeRemove, 1);

    // A move: takeItem/insertItem would emit two events, but the list reports
    // one rowsMoved and the preview is rebuilt exactly once.
    CheckedItemList::addPaths(list, {QStringLiteral("/tmp/a.txt"), QStringLiteral("/tmp/b.txt")});
    list->setCurrentRow(0);
    const int beforeMove = MainWindowTestAccess::previewRebuilds(window);
    CheckedItemList::moveSelected(list, 1);
    QCOMPARE(MainWindowTestAccess::previewRebuilds(window) - beforeMove, 1);
    QCOMPARE(list->item(0)->text(), QDir::toNativeSeparators(QStringLiteral("/tmp/b.txt")));
    QCOMPARE(list->currentRow(), 1);
}

// A failed reload must not keep the previous binary's list: a stale id in
// the preview would reach the launch validation. The combo keeps only
// Auto-detect; m_hashTypesPath is what lets a changed path re-query.
void TestMainWindow::aFailedReloadClearsTheHashTypes()
{
    TestEnvironment::useMissingHashcatPath();

    m_fixture.startWatchdog();
    MainWindow window;
    MainWindowTestAccess::ui(window)->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath,
                                       QStringLiteral("/nonexistent/hashcat-broken"));
    MainWindowTestAccess::reloadHashTypes(window);
    QTRY_VERIFY_WITH_TIMEOUT(!MainWindowTestAccess::hashTypeLoader(window).isLoading(),
                             AppConstants::Hashcat::QueryTimeoutMs);

    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 1);
    QVERIFY(!MainWindowTestAccess::ui(window)->lineEdit_command->text().contains(
        QStringLiteral("--hash-type")));
}

// The recovery path: the binary at the same path is repaired, and accepting
// Settings again re-queries because the failed reload left the combo empty.
void TestMainWindow::retryingTheSamePathAfterAFailureReQueries()
{
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString binary = directory.filePath(QStringLiteral("hashcat-repaired"));
    QFile script(binary);
    QVERIFY(script.open(QIODevice::WriteOnly));
    script.write("#!/bin/sh\nexit 1\n");
    script.close();
    QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, binary);

    m_fixture.startWatchdog();
    MainWindow window;
    QTRY_VERIFY_WITH_TIMEOUT(!MainWindowTestAccess::hashTypeLoader(window).isLoading(),
                             AppConstants::Hashcat::QueryTimeoutMs);
    // Only the permanent Auto-detect entry survives a failed first query.
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->count(), 1);

    // Repair the binary at the same path, then accept Settings again. The
    // watchdog has done its job (the failure box); stop it so it cannot race
    // the recorder for the settings dialog.
    m_fixture.stopWatchdog();
    QVERIFY(script.open(QIODevice::WriteOnly | QIODevice::Truncate));
    script.write("#!/bin/sh\nprintf '{\"1400\":{\"name\":\"SHA2-256\"}}\\n'\nexit 0\n");
    script.close();

    TestEnvironment::ModalRecorder recorder;
    recorder.saveSettingsDialog = true;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&window, "settingsTriggered"));

    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 2,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(1).toUInt(), 1400U);
#endif
}

// The refill is a bulk write: a reload that replaces the list costs exactly
// one preview rebuild, not one per combo event.
void TestMainWindow::aReloadRebuildsThePreviewOnce()
{
    const QString stubA = TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat-reload-a"),
                                                          "#!/bin/sh\n"
                                                          "printf '{\"0\":{\"name\":\"MD5\"}}\\n'\n"
                                                          "exit 0\n");
    const QString stubB = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-reload-b"), "#!/bin/sh\n"
                                                 "printf '{\"1000\":{\"name\":\"NTLM\"}}\\n'\n"
                                                 "exit 0\n");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stubA.isEmpty() && !stubB.isEmpty(), "the shell stubs could not be written");
#endif
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubA);

    MainWindow window;
    QTRY_VERIFY_WITH_TIMEOUT(MainWindowTestAccess::ui(window)->comboBox_hash_type->count() == 2,
                             AppConstants::Hashcat::QueryTimeoutMs);

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubB);
    const int before = MainWindowTestAccess::previewRebuilds(window);
    MainWindowTestAccess::reloadHashTypes(window);
    QTRY_VERIFY_WITH_TIMEOUT(
        MainWindowTestAccess::ui(window)->comboBox_hash_type->itemData(1).toUInt() == 1000U,
        AppConstants::Hashcat::QueryTimeoutMs);
    QCOMPARE(MainWindowTestAccess::previewRebuilds(window) - before, 1);
}

// While a reload is in flight the combo still holds the old binary's list. An
// id only the incoming binary knows must be called "still loading", not
// unsupported, and must not change the form.
void TestMainWindow::anIdentifyResultDuringAReloadSaysTheListIsStillLoading()
{
    const QString stubA = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-identify-a"),
        "#!/bin/sh\nprintf '{\"0\":{\"name\":\"MD5\"}}\\n'\nexit 0\n");
    const QString stubB = TestEnvironment::writeShellStub(
        QStringLiteral("stub-hashcat-identify-b"),
        "#!/bin/sh\nsleep 1\nprintf '{\"1000\":{\"name\":\"NTLM\"}}\\n'\nexit 0\n");
#ifdef Q_OS_WIN
    QSKIP("no shell stub on this platform");
#else
    QVERIFY2(!stubA.isEmpty() && !stubB.isEmpty(), "the shell stubs could not be written");
#endif
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubA);

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    QTRY_VERIFY_WITH_TIMEOUT(ui->comboBox_hash_type->count() == 2,
                             AppConstants::Hashcat::QueryTimeoutMs);
    QVERIFY(!MainWindowTestAccess::hashTypeLoader(window).isLoading());

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, stubB);
    MainWindowTestAccess::reloadHashTypes(window);
    QVERIFY(MainWindowTestAccess::hashTypeLoader(window).isLoading());
    QVERIFY(ui->comboBox_hash_type->findData(1000) < 0);
    const QVariant beforeType = ui->comboBox_hash_type->currentData();
    const QString beforeInput = ui->lineEdit_hashfile->text();

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(!MainWindowTestAccess::applyIdentifiedHashType(window, 1000, QStringLiteral("a-hash")));

    QVERIFY(recorder.messageBoxSeen);
    QVERIFY(recorder.text.contains(QStringLiteral("still loading")));
    QVERIFY(!recorder.text.contains(QStringLiteral("not in this hashcat")));
    QCOMPARE(ui->comboBox_hash_type->currentData(), beforeType);
    QCOMPARE(ui->lineEdit_hashfile->text(), beforeInput);

    QTRY_VERIFY_WITH_TIMEOUT(!MainWindowTestAccess::hashTypeLoader(window).isLoading(),
                             AppConstants::Hashcat::QueryTimeoutMs);
}

void TestMainWindow::menuMnemonicsAreUnique()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    int withMnemonic = 0;
    for (QMenu *menu : {ui->menuFile, ui->menuTools, ui->menuHelp}) {
        // One set per menu: a mnemonic only conflicts within the menu it is in.
        QSet<QChar> seen;
        const QList<QAction *> menuActions = menu->actions();
        for (QAction *action : menuActions) {
            if (action->isSeparator() || !action->isEnabled()) {
                continue;
            }
            const QChar mnemonic = TestEnvironment::mnemonicOf(action->text());
            if (mnemonic.isNull()) {
                continue;
            }
            QVERIFY2(!seen.contains(mnemonic),
                     qPrintable(QStringLiteral("duplicate %1 mnemonic: %2")
                                    .arg(menu->title(), QString(mnemonic))));
            seen.insert(mnemonic);
            ++withMnemonic;
        }
    }
    // Menus without any mnemonic would make the duplicate check vacuous.
    QVERIFY(withMnemonic >= 3);
}

// A mnemonic only conflicts while both widgets are on screen: check each
// visible set (per tab, per attack mode) on its own and against the menu bar.
void TestMainWindow::labelMnemonicsAreUnique()
{
    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);

    QSet<QChar> menuMnemonics;
    const QList<QAction *> barActions = ui->menuBar->actions();
    for (const QAction *action : barActions) {
        const QChar mnemonic = TestEnvironment::mnemonicOf(action->text());
        if (!mnemonic.isNull()) {
            menuMnemonics.insert(mnemonic);
        }
    }
    QVERIFY2(menuMnemonics.size() >= 3, "the menu bar lost its mnemonics");

    const QList<QLabel *> labels = window.findChildren<QLabel *>();
    int seenMnemonics = 0;
    const auto checkVisibleSet = [&](const QString &where) {
        QSet<QChar> seen;
        for (const QLabel *label : labels) {
            if (!label->isVisibleTo(&window)) {
                continue;
            }
            const QChar mnemonic = TestEnvironment::mnemonicOf(label->text());
            if (mnemonic.isNull()) {
                continue;
            }
            QVERIFY2(!seen.contains(mnemonic),
                     qPrintable(QStringLiteral("%1: duplicate label mnemonic %2 (%3)")
                                    .arg(where, QString(mnemonic), label->objectName())));
            QVERIFY2(!menuMnemonics.contains(mnemonic),
                     qPrintable(QStringLiteral("%1: label mnemonic %2 of %3 shadows the menu bar")
                                    .arg(where, QString(mnemonic), label->objectName())));
            seen.insert(mnemonic);
            ++seenMnemonics;
        }
    };

    for (int tab = 0; tab < ui->tabWidget_main->count(); ++tab) {
        ui->tabWidget_main->setCurrentIndex(tab);
        if (ui->tabWidget_main->widget(tab) != ui->tab_attack) {
            checkVisibleSet(ui->tabWidget_main->tabText(tab));
            continue;
        }
        for (int mode = 0; mode < ui->comboBox_attack->count(); ++mode) {
            ui->comboBox_attack->setCurrentIndex(mode);
            checkVisibleSet(ui->comboBox_attack->itemText(mode));
        }
    }

    // A run that finds no mnemonic at all proves nothing.
    QVERIFY(seenMnemonics >= 30);
}

void TestMainWindow::applyingAKnownModeKeepsAnUnchangedInput()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    ui->comboBox_hash_type->addItem(QStringLiteral("1000 | NTLM"), 1000);
    ui->lineEdit_hashfile->setText(QStringLiteral("some-hash"));

    QVERIFY(MainWindowTestAccess::applyIdentifiedHashType(window, 1000, std::nullopt));
    QCOMPARE(ui->comboBox_hash_type->currentData().toUInt(), 1000U);
    QCOMPARE(ui->lineEdit_hashfile->text(), QStringLiteral("some-hash"));
}

void TestMainWindow::applyingAnEditedInputWritesTheRawText()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    ui->lineEdit_hashfile->setText(QStringLiteral("original"));

    QVERIFY(MainWindowTestAccess::applyIdentifiedHashType(
        window, 0, std::optional<QString>(QStringLiteral("edited-hash"))));
    QCOMPARE(ui->comboBox_hash_type->currentData().toUInt(), 0U);
    QCOMPARE(ui->lineEdit_hashfile->text(), QStringLiteral("edited-hash"));
}

void TestMainWindow::anUnknownModeIsRefused()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    ui->lineEdit_hashfile->setText(QStringLiteral("some-hash"));
    const QVariant beforeType = ui->comboBox_hash_type->currentData();

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(!MainWindowTestAccess::applyIdentifiedHashType(window, 999999, std::nullopt));

    QVERIFY(recorder.messageBoxSeen);
    QVERIFY(recorder.text.contains(QStringLiteral("not in this hashcat")));
    QCOMPARE(ui->comboBox_hash_type->currentData(), beforeType);
    QCOMPARE(ui->lineEdit_hashfile->text(), QStringLiteral("some-hash"));
}

void TestMainWindow::maskLibraryApplyWritesWidgetsAndPreview()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    const int bruteForce = ui->comboBox_attack->findData(int(AttackMode::BruteForce));
    QVERIFY(bruteForce >= 0);
    ui->comboBox_attack->setCurrentIndex(bruteForce);

    // Stale preset state a fixed template has to overwrite.
    ui->checkBox_increment->setChecked(true);
    ui->checkBox_increment_inverse->setChecked(true);
    ui->spinBox_increment_min->setValue(2);
    ui->spinBox_increment_max->setValue(5);
    ui->checkBox_custom_charset2->setChecked(true);
    ui->lineEdit_custom_charset2->setText(QStringLiteral("stale"));

    MaskLibrary::Preset fixed;
    fixed.mask = QStringLiteral("?d?d?d?d");
    fixed.charsets.at(0) = QStringLiteral("?h");
    MainWindowTestAccess::applyMaskLibrary(window, fixed);

    QCOMPARE(ui->lineEdit_mask->text(), QStringLiteral("?d?d?d?d"));
    QVERIFY(ui->checkBox_custom_charset1->isChecked());
    QCOMPARE(ui->lineEdit_custom_charset1->text(), QStringLiteral("?h"));
    // Unused rows keep their typed values, but an increment-off preset resets
    // the bounds to the defaults instead of resurrecting stale ones.
    QVERIFY(!ui->checkBox_custom_charset2->isChecked());
    QCOMPARE(ui->lineEdit_custom_charset2->text(), QStringLiteral("stale"));
    QVERIFY(!ui->checkBox_increment->isChecked());
    QVERIFY(!ui->checkBox_increment_inverse->isChecked());
    QCOMPARE(ui->spinBox_increment_min->value(), AppConstants::Defaults::IncrementMin);
    QCOMPARE(ui->spinBox_increment_max->value(), AppConstants::Defaults::IncrementMax);

    MainWindowTestAccess::flushCommandPreview(window);
    const QStringList arguments = MainWindowTestAccess::generateArguments(window);
    QVERIFY(arguments.contains(QStringLiteral("?d?d?d?d")));
    QVERIFY(arguments.contains(QStringLiteral("?h")));
    QVERIFY(ui->lineEdit_command->text().contains(QStringLiteral("?d?d?d?d")));

    QVERIFY(!arguments.contains(QStringLiteral("stale")));
    QVERIFY(!arguments.contains(QStringLiteral("--increment-min")));

    // The inverse flag is part of the preset now, not cleared on apply.
    MaskLibrary::Preset inverse;
    inverse.mask = QStringLiteral("?d?d");
    inverse.increment = true;
    inverse.incrementMin = 1;
    inverse.incrementMax = 2;
    inverse.incrementInverse = true;
    MainWindowTestAccess::applyMaskLibrary(window, inverse);
    QVERIFY(ui->checkBox_increment->isChecked());
    QVERIFY(ui->checkBox_increment_inverse->isChecked());
    QCOMPARE(ui->spinBox_increment_min->value(), 1);
    QCOMPARE(ui->spinBox_increment_max->value(), 2);
}

void TestMainWindow::maskLibraryDialogShowsTheCommandPreview()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    ui->comboBox_hash_type->setCurrentIndex(ui->comboBox_hash_type->findData(0));
    ui->comboBox_attack->setCurrentIndex(
        ui->comboBox_attack->findData(int(AttackMode::BruteForce)));
    ui->lineEdit_mask->setText(QStringLiteral("?d?d"));

    const std::unique_ptr<MaskLibraryDialog> dialog =
        MainWindowTestAccess::makeMaskLibraryDialog(window);
    auto *templateCommand =
        dialog->findChild<QLineEdit *>(QStringLiteral("lineEdit_template_command"));
    auto *builderCommand =
        dialog->findChild<QLineEdit *>(QStringLiteral("lineEdit_builder_command"));
    if (templateCommand == nullptr || builderCommand == nullptr) {
        QFAIL("the dialog command previews are missing");
    }
    QVERIFY(templateCommand->isReadOnly());
    QVERIFY(builderCommand->isReadOnly());

    // The builder starts from the main mask and updates as it changes.
    QVERIFY(builderCommand->text().contains(QStringLiteral("--attack-mode 3")));
    QVERIFY(builderCommand->text().contains(QStringLiteral("--hash-type 0")));
    QVERIFY(builderCommand->text().contains(QStringLiteral("?d?d")));
    auto *token = dialog->findChild<QComboBox *>(QStringLiteral("comboBox_builder_token"));
    token->setCurrentIndex(token->findData(QStringLiteral("?l")));
    dialog->findChild<QPushButton *>(QStringLiteral("pushButton_builder_add"))->click();
    QVERIFY(builderCommand->text().contains(QStringLiteral("?d?d?l")));

    // Selecting a template shows its whole preset in the command.
    auto *tree = dialog->findChild<QTreeWidget *>(QStringLiteral("treeWidget_templates"));
    const QList<QTreeWidgetItem *> items =
        tree->findItems(QStringLiteral("Incrementing PIN"), Qt::MatchExactly | Qt::MatchRecursive);
    QCOMPARE(items.size(), 1);
    tree->setCurrentItem(items.first());
    QVERIFY(!templateCommand->isHidden());
    QVERIFY(templateCommand->text().contains(QStringLiteral("?d?d?d?d?d?d?d?d")));
    QVERIFY(templateCommand->text().contains(QStringLiteral("--increment-min 4")));
    QVERIFY(templateCommand->text().contains(QStringLiteral("--increment-max 8")));

    const QList<QTreeWidgetItem *> custom =
        tree->findItems(QStringLiteral("Vowels and digits"), Qt::MatchExactly | Qt::MatchRecursive);
    QCOMPARE(custom.size(), 1);
    tree->setCurrentItem(custom.first());
    QVERIFY(templateCommand->text().contains(QStringLiteral("--custom-charset1")));
    QVERIFY(templateCommand->text().contains(QStringLiteral("aeiou?d")));
}

void TestMainWindow::maskAndCharsetProblemsFocusTheirFields()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    LaunchValidator::LaunchProblem problem;
    problem.detail = QStringLiteral("/tmp/masks.hcmask");

    for (const LaunchValidator::LaunchError code :
         {LaunchValidator::LaunchError::InvalidMaskFile,
          LaunchValidator::LaunchError::MaskFileNotAllowed,
          LaunchValidator::LaunchError::MaskFileWithCharset,
          LaunchValidator::LaunchError::InvalidMask}) {
        problem.code = code;
        ui->tabWidget_main->setCurrentWidget(ui->tab_general);
        MainWindowTestAccess::focusLaunchProblem(window, problem);
        QCOMPARE(ui->tabWidget_main->currentWidget(), ui->tab_attack);
        QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_mask));
    }

    const int bruteForce = ui->comboBox_attack->findData(int(AttackMode::BruteForce));
    QVERIFY(bruteForce >= 0);
    ui->comboBox_attack->setCurrentIndex(bruteForce);
    ui->checkBox_custom_charset5->setChecked(true);
    ui->lineEdit_custom_charset5->setText(QStringLiteral("/tmp/charsets"));
    problem.code = LaunchValidator::LaunchError::InvalidCharsetFile;
    problem.detail = ui->lineEdit_custom_charset5->text();
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(ui->tabWidget_main->currentWidget(), ui->tab_attack);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_custom_charset5));

    problem.code = LaunchValidator::LaunchError::InvalidCharset;
    problem.detail = ui->lineEdit_custom_charset5->text();
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_custom_charset5));

    // A checked but empty row is focusable and is the offending field.
    ui->checkBox_custom_charset1->setChecked(true);
    ui->lineEdit_custom_charset1->clear();
    problem.code = LaunchValidator::LaunchError::InvalidCharset;
    problem.detail = QStringLiteral("Custom charset ?1 is empty or not enabled.");
    problem.charsetIndex = 0;
    problem.charsetFromOverride = false;
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(ui->tabWidget_main->currentWidget(), ui->tab_attack);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_custom_charset1));

    // An unchecked, disabled custom charset focuses the mask field, not a hidden tab.
    ui->checkBox_custom_charset1->setChecked(false);
    ui->lineEdit_custom_charset1->clear();
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(ui->tabWidget_main->currentWidget(), ui->tab_attack);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_mask));

    // Disabled stale rows cannot take focus.
    ui->lineEdit_custom_charset1->setText(QStringLiteral("stale"));
    QVERIFY(!ui->lineEdit_custom_charset1->isEnabled());
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_mask));
    ui->lineEdit_custom_charset1->clear();

    // A collision focuses its first role's field, then the second's; a
    // charset field matches either spelling in the two-path detail.
    problem.code = LaunchValidator::LaunchError::PathCollision;
    problem.firstRole = LaunchValidator::PathRole::MaskFile;
    problem.secondRole = LaunchValidator::PathRole::Outfile;
    problem.detail = QStringLiteral("/tmp/masks.hcmask");
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_mask));

    problem.firstRole = LaunchValidator::PathRole::CharsetFile;
    problem.secondRole = LaunchValidator::PathRole::Potfile;
    problem.detail = QStringLiteral("/elsewhere\n/tmp/charsets");
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_custom_charset5));

    // A Token Mask cN= charset file collision focuses the settings line.
    const int tokenMask = ui->comboBox_attack->findData(int(AttackMode::TokenMask));
    QVERIFY(tokenMask >= 0);
    ui->comboBox_attack->setCurrentIndex(tokenMask);
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=/tmp/token-sets"));
    problem.firstRole = LaunchValidator::PathRole::CharsetFile;
    problem.secondRole = LaunchValidator::PathRole::Outfile;
    problem.detail = QStringLiteral("/tmp/token-sets");
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_tokenmask_extra));

    // A Token Mask cN= override is the offending charset even when the
    // native row still holds a value: focus the overrides line, not the row.
    ui->checkBox_custom_charset1->setChecked(true);
    ui->lineEdit_custom_charset1->setText(QStringLiteral("native-value"));
    problem = {};
    problem.code = LaunchValidator::LaunchError::InvalidCharset;
    problem.detail = QStringLiteral("Custom charset ?1 is empty or not enabled.");
    problem.charsetIndex = 0;
    problem.charsetFromOverride = true;
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(ui->tabWidget_main->currentWidget(), ui->tab_attack);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_tokenmask_extra));

    problem.code = LaunchValidator::LaunchError::InvalidCharsetFile;
    problem.detail = QStringLiteral("/tmp/token-set-directory");
    problem.charsetFromOverride = true;
    ui->tabWidget_main->setCurrentWidget(ui->tab_general);
    MainWindowTestAccess::focusLaunchProblem(window, problem);
    QCOMPARE(window.focusWidget(), qobject_cast<QWidget *>(ui->lineEdit_tokenmask_extra));
}

void TestMainWindow::maskFeedbackFollowsTheMask()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    QLabel *feedback = ui->label_mask_feedback;
    QLabel *icon = ui->label_mask_feedback_icon;
    QCOMPARE(feedback->textFormat(), Qt::PlainText);
    const auto showsText = [feedback, icon] {
        return !feedback->isHidden() && !feedback->text().isEmpty() && !icon->pixmap().isNull();
    };

    const int bruteForce = ui->comboBox_attack->findData(int(AttackMode::BruteForce));
    QVERIFY(bruteForce >= 0);
    ui->comboBox_attack->setCurrentIndex(bruteForce);
    QVERIFY(!showsText());

    // An undefined slot is named, and filling it clears the line.
    ui->lineEdit_mask->setText(QStringLiteral("?1?d"));
    QVERIFY(showsText());
    ui->checkBox_custom_charset1->setChecked(true);
    ui->lineEdit_custom_charset1->setText(QStringLiteral("ab"));
    QVERIFY(!showsText());

    ui->lineEdit_mask->setText(QStringLiteral("?d?"));
    QVERIFY(showsText());
    ui->lineEdit_mask->setText(QStringLiteral("?d?d"));
    QVERIFY(!showsText());

    // An increment range past the mask is named too, and clearing it clears it.
    ui->checkBox_increment->setChecked(true);
    ui->spinBox_increment_min->setValue(5);
    QVERIFY(showsText());
    ui->spinBox_increment_min->setValue(1);
    QVERIFY(!showsText());
    ui->checkBox_increment->setChecked(false);

    // A mask file's lines are not one mask; launch validation owns them.
    const QString maskFile =
        TestEnvironment::scratchDir().filePath(QStringLiteral("mask-feedback-hidden.hcmask"));
    QVERIFY(TestEnvironment::writeFile(maskFile, QByteArrayLiteral("?d\n")));
    ui->lineEdit_mask->setText(maskFile);
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("cannot be combined")));
    // Without an emitted charset there is nothing to say about the file.
    ui->checkBox_custom_charset1->setChecked(false);
    QVERIFY(!showsText());
    ui->lineEdit_mask->clear();

    const QString folder = TestEnvironment::scratchDir().path();
    ui->lineEdit_mask->setText(folder);
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("folder")));
    ui->lineEdit_mask->clear();
    QVERIFY(!showsText());

    const QString unreadable =
        TestEnvironment::scratchDir().filePath(QStringLiteral("unreadable-feedback.hcmask"));
    QVERIFY(TestEnvironment::writeFile(unreadable, QByteArrayLiteral("?d\n")));
    QFile unreadableFile(unreadable);
    QVERIFY(unreadableFile.setPermissions(QFileDevice::WriteOwner));
    if (!QFileInfo(unreadable).isReadable()) {
        ui->lineEdit_mask->setText(unreadable);
        QVERIFY(showsText());
        QVERIFY(feedback->text().contains(QStringLiteral("readable")));
        ui->lineEdit_mask->clear();
    }
    QVERIFY(unreadableFile.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner));

    // Token Mask: a cN= override defines the slot without touching the rows.
    ui->checkBox_custom_charset1->setChecked(false);
    ui->lineEdit_custom_charset1->clear();
    const int tokenMask = ui->comboBox_attack->findData(int(AttackMode::TokenMask));
    QVERIFY(tokenMask >= 0);
    ui->comboBox_attack->setCurrentIndex(tokenMask);
    ui->lineEdit_mask->setText(QStringLiteral("?1"));
    QVERIFY(showsText());
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=tokens.txt"));
    QVERIFY(!showsText());

    // The extra settings split on any whitespace, like the collector does.
    // The mask names slot 2, so only the split-out c2= can clear the line.
    ui->lineEdit_mask->setText(QStringLiteral("?2"));
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=tokens.txt\tc2=more"));
    QVERIFY(!showsText());

    // A cN= beyond the eight slots is ignored, never indexed.
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c9=boom"));
    QVERIFY(showsText());

    // An empty cN= is refused only when the mask references it.
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1="));
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("empty")));
    ui->lineEdit_mask->setText(QStringLiteral("?d"));
    QVERIFY(!showsText());

    // An existing mask file is a launch error there, so it is not hidden.
    const QString file =
        TestEnvironment::scratchDir().filePath(QStringLiteral("mask-feedback.hcmask"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("?d\n")));
    ui->lineEdit_mask->setText(file);
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("does not read a mask file")));

    // A checked charset path is validated in Token Mask too.
    ui->lineEdit_mask->setText(QStringLiteral("?1"));
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=") + folder);
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("folder")));

    // Under --hex-charset, Token Mask inline charsets need hex pairs.
    ui->lineEdit_tokenmask_extra->clear();
    ui->checkBox_hex_charset->setChecked(true);
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=abc"));
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("hexadecimal")));
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=616263"));
    QVERIFY(!showsText());
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=?d41"));
    QVERIFY(!showsText());
    ui->checkBox_hex_charset->setChecked(false);

    // Token Mask inline charset syntax and references are checked without hex.
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=?x"));
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("invalid mask token")));
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=?2"));
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("empty or undefined")));
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=?1"));
    QVERIFY(showsText());
    QVERIFY(feedback->text().contains(QStringLiteral("references itself")));
    ui->lineEdit_tokenmask_extra->setText(QStringLiteral("c1=?2 c2=abc"));
    QVERIFY(!showsText());
    ui->lineEdit_tokenmask_extra->clear();
}

void TestMainWindow::maskLibraryDialogGatesItsStore()
{
    TestEnvironment::useMissingHashcatPath();

    // A newer file makes the store read-only for the session.
    const QString path = StateFile::maskLibraryFilePath();
    QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version + 1);
    section.insert(QStringLiteral("values"), values);
    QJsonObject sections;
    sections.insert(QString(AppConstants::FileSections::MaskLibrary), section);
    QJsonObject root;
    root.insert(QStringLiteral("sections"), sections);
    QVERIFY(TestEnvironment::writeFile(path, QJsonDocument(root).toJson(QJsonDocument::Indented)));

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    const int bruteForce = ui->comboBox_attack->findData(int(AttackMode::BruteForce));
    QVERIFY(bruteForce >= 0);
    ui->comboBox_attack->setCurrentIndex(bruteForce);

    const std::unique_ptr<MaskLibraryDialog> dialog =
        MainWindowTestAccess::makeMaskLibraryDialog(window);
    QVERIFY(dialog != nullptr);

    auto *import =
        dialog->findChild<QPushButton *>(QStringLiteral("pushButton_import_mask_library"));
    QVERIFY(import != nullptr);
    QVERIFY(!import->isEnabled());
    auto *exportLibrary =
        dialog->findChild<QPushButton *>(QStringLiteral("pushButton_export_mask_library"));
    QVERIFY(exportLibrary != nullptr);
    QVERIFY(!exportLibrary->isEnabled());

    // Saving from the builder is refused too, even with a valid mask.
    auto *token = dialog->findChild<QComboBox *>(QStringLiteral("comboBox_builder_token"));
    token->setCurrentIndex(token->findData(QStringLiteral("?d")));
    dialog->findChild<QPushButton *>(QStringLiteral("pushButton_builder_add"))->click();
    auto *saveTemplate =
        dialog->findChild<QPushButton *>(QStringLiteral("pushButton_builder_save_template"));
    QVERIFY(saveTemplate != nullptr);
    QVERIFY(!saveTemplate->isEnabled());

    auto *note = dialog->findChild<QLabel *>(QStringLiteral("label_store_note"));
    QVERIFY(note != nullptr);
    QVERIFY(!note->text().isEmpty());
    QVERIFY(note->text().contains(QDir::toNativeSeparators(path)));
}

void TestMainWindow::maskLibraryExportImportsBack()
{
    TestEnvironment::useMissingHashcatPath();

    const QString libraryPath = StateFile::maskLibraryFilePath();
    MaskLibrary::Template seed;
    seed.category = MaskLibrary::TemplateCategory::User;
    seed.title = QStringLiteral("Seed");
    seed.mask = QStringLiteral("?d?d");
    QString error;
    QVERIFY2(UserMaskLibrary::save(libraryPath, {seed}, &error), qPrintable(error));

    const QString exportPath =
        TestEnvironment::scratchDir().filePath(QStringLiteral("mask-library-export.json"));
    QFile::remove(exportPath);

    {
        MainWindow window;
        Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
        ui->comboBox_attack->setCurrentIndex(
            ui->comboBox_attack->findData(int(AttackMode::BruteForce)));
        const std::unique_ptr<MaskLibraryDialog> dialog =
            MainWindowTestAccess::makeMaskLibraryDialog(window);

        TestEnvironment::ModalRecorder recorder;
        recorder.pickFile = exportPath;
        recorder.start();
        dialog->findChild<QPushButton *>(QStringLiteral("pushButton_export_mask_library"))->click();
        QVERIFY(recorder.messageBoxSeen);
        QVERIFY2(recorder.text.contains(QStringLiteral("Exported")), qPrintable(recorder.text));
    }
    QVERIFY(QFile::exists(exportPath));

    // A fresh store imports the export back: the local file starts missing.
    QFile::remove(libraryPath);
    {
        MainWindow window;
        Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
        ui->comboBox_attack->setCurrentIndex(
            ui->comboBox_attack->findData(int(AttackMode::BruteForce)));
        const std::unique_ptr<MaskLibraryDialog> dialog =
            MainWindowTestAccess::makeMaskLibraryDialog(window);

        TestEnvironment::ModalRecorder recorder;
        recorder.pickFile = exportPath;
        recorder.start();
        dialog->findChild<QPushButton *>(QStringLiteral("pushButton_import_mask_library"))->click();
        QVERIFY(recorder.messageBoxSeen);
        QVERIFY2(recorder.text.contains(QStringLiteral("imported")), qPrintable(recorder.text));
    }

    const UserMaskLibrary::LoadResult reloaded = UserMaskLibrary::load(libraryPath, QString());
    QCOMPARE(reloaded.entries.size(), 1);
    QCOMPARE(reloaded.entries.first().title, seed.title);
    QCOMPARE(reloaded.entries.first().mask, seed.mask);
}

void TestMainWindow::maskLibraryBuilderIgnoresAMaskFilePath()
{
    TestEnvironment::useMissingHashcatPath();

    const QString file =
        TestEnvironment::scratchDir().filePath(QStringLiteral("builder-mask.hcmask"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("?d?d\n")));

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_attack->setCurrentIndex(
        ui->comboBox_attack->findData(int(AttackMode::BruteForce)));

    // A path is not a list of literal positions.
    ui->lineEdit_mask->setText(file);
    std::unique_ptr<MaskLibraryDialog> dialog = MainWindowTestAccess::makeMaskLibraryDialog(window);
    auto *positions =
        dialog->findChild<QListWidget *>(QStringLiteral("listWidget_builder_positions"));
    auto *validation = dialog->findChild<QLabel *>(QStringLiteral("label_builder_validation"));
    QVERIFY(positions != nullptr);
    QCOMPARE(positions->count(), 0);
    QVERIFY(validation->text().contains(QStringLiteral("builder starts empty")));
    dialog.reset();

    ui->lineEdit_mask->setText(QStringLiteral("?d?d"));
    dialog = MainWindowTestAccess::makeMaskLibraryDialog(window);
    positions = dialog->findChild<QListWidget *>(QStringLiteral("listWidget_builder_positions"));
    QVERIFY(positions != nullptr);
    QCOMPARE(positions->count(), 2);
}

void TestMainWindow::maskLibraryCharsetPickerKeepsThePath()
{
    TestEnvironment::useMissingHashcatPath();

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_attack->setCurrentIndex(
        ui->comboBox_attack->findData(int(AttackMode::BruteForce)));

    const QString plain =
        TestEnvironment::scratchDir().filePath(QStringLiteral("picker-path.hcchr"));
    QVERIFY(TestEnvironment::writeFile(plain, QByteArrayLiteral("abc\n")));
    // The whole row follows its checkbox, including the file picker.
    QVERIFY(!ui->checkBox_custom_charset1->isChecked());
    QVERIFY(!ui->lineEdit_custom_charset1->isEnabled());
    QVERIFY(!ui->pushButton_open_custom_charset1->isEnabled());
    ui->checkBox_custom_charset1->setChecked(true);
    QVERIFY(ui->pushButton_open_custom_charset1->isEnabled());

    TestEnvironment::ModalRecorder recorder;
    recorder.pickFile = plain;
    recorder.start();
    ui->pushButton_open_custom_charset1->click();
    QVERIFY(ui->checkBox_custom_charset1->isChecked());
    QCOMPARE(ui->lineEdit_custom_charset1->text(), QDir::toNativeSeparators(plain));
}

void TestMainWindow::maskLibraryImportFailureLeavesTheStoreUnchanged()
{
    TestEnvironment::useMissingHashcatPath();

    const QString libraryPath = StateFile::maskLibraryFilePath();
    MaskLibrary::Template local;
    local.category = MaskLibrary::TemplateCategory::User;
    local.title = QStringLiteral("Local");
    local.mask = QStringLiteral("?d");
    QString error;
    QVERIFY2(UserMaskLibrary::save(libraryPath, {local}, &error), qPrintable(error));

    MaskLibrary::Template incoming;
    incoming.category = MaskLibrary::TemplateCategory::User;
    incoming.title = QStringLiteral("Incoming");
    incoming.mask = QStringLiteral("?l");
    const QString importPath =
        TestEnvironment::scratchDir().filePath(QStringLiteral("import-failing.json"));
    QVERIFY2(UserMaskLibrary::save(importPath, {incoming}, &error), qPrintable(error));

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_attack->setCurrentIndex(
        ui->comboBox_attack->findData(int(AttackMode::BruteForce)));
    const std::unique_ptr<MaskLibraryDialog> dialog =
        MainWindowTestAccess::makeMaskLibraryDialog(window);

    // A directory the process cannot write to makes QSaveFile fail; root
    // ignores the permission bits, so the test skips there.
    const QString directory = QFileInfo(libraryPath).absolutePath();
    const QFile::Permissions original = QFile::permissions(directory);
    QFile::setPermissions(directory, QFile::ReadOwner | QFile::ExeOwner);
    if (QFileInfo(directory).isWritable()) {
        QFile::setPermissions(directory, original);
        QSKIP("permissions do not stop this process from writing");
    }

    TestEnvironment::ModalRecorder recorder;
    recorder.pickFile = importPath;
    recorder.start();
    dialog->findChild<QPushButton *>(QStringLiteral("pushButton_import_mask_library"))->click();
    QFile::setPermissions(directory, original);

    QVERIFY(recorder.messageBoxSeen);
    // The file kept its one entry and the tree never gained the imported one.
    const UserMaskLibrary::LoadResult reloaded = UserMaskLibrary::load(libraryPath, QString());
    QCOMPARE(reloaded.entries.size(), 1);
    QCOMPARE(reloaded.entries.first().title, local.title);
    auto *tree = dialog->findChild<QTreeWidget *>(QStringLiteral("treeWidget_templates"));
    QVERIFY(tree != nullptr);
    QVERIFY(tree->findItems(incoming.title, Qt::MatchExactly | Qt::MatchRecursive).isEmpty());
}

void TestMainWindow::maskLibraryEditsAnEntryInPlace()
{
    TestEnvironment::useMissingHashcatPath();

    const QString libraryPath = StateFile::maskLibraryFilePath();
    MaskLibrary::Template seed;
    seed.category = MaskLibrary::TemplateCategory::User;
    seed.title = QStringLiteral("Seed");
    seed.mask = QStringLiteral("?d");
    seed.example = QStringLiteral("1");
    QString error;
    QVERIFY2(UserMaskLibrary::save(libraryPath, {seed}, &error), qPrintable(error));

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_attack->setCurrentIndex(
        ui->comboBox_attack->findData(int(AttackMode::BruteForce)));

    const auto makeDialog = [&window] {
        return MainWindowTestAccess::makeMaskLibraryDialog(window);
    };
    const auto selectSeed = [](MaskLibraryDialog &dialog) {
        auto *tree = dialog.findChild<QTreeWidget *>(QStringLiteral("treeWidget_templates"));
        const QList<QTreeWidgetItem *> items =
            tree->findItems(QStringLiteral("Seed"), Qt::MatchExactly | Qt::MatchRecursive);
        QVERIFY2(items.size() == 1, "Seed template is missing");
        tree->setCurrentItem(items.first());
    };
    const auto edit = [](MaskLibraryDialog &dialog) {
        dialog.findChild<QPushButton *>(QStringLiteral("pushButton_edit_template"))->click();
    };
    const auto save = [](MaskLibraryDialog &dialog) {
        dialog.findChild<QPushButton *>(QStringLiteral("pushButton_builder_save_template"))
            ->click();
    };

    // An edit that keeps the mask keeps its example too.
    {
        const std::unique_ptr<MaskLibraryDialog> dialog = makeDialog();
        selectSeed(*dialog);
        edit(*dialog);
        save(*dialog);
    }
    UserMaskLibrary::LoadResult reloaded = UserMaskLibrary::load(libraryPath, QString());
    QCOMPARE(reloaded.entries.size(), 1);
    QCOMPARE(reloaded.entries.first().mask, QStringLiteral("?d"));
    QCOMPARE(reloaded.entries.first().example, QStringLiteral("1"));

    // A changed mask drops the stored example: it may no longer fit.
    {
        const std::unique_ptr<MaskLibraryDialog> dialog = makeDialog();
        selectSeed(*dialog);
        edit(*dialog);
        auto *token = dialog->findChild<QComboBox *>(QStringLiteral("comboBox_builder_token"));
        token->setCurrentIndex(token->findData(QStringLiteral("?l")));
        dialog->findChild<QPushButton *>(QStringLiteral("pushButton_builder_add"))->click();
        save(*dialog);
    }
    reloaded = UserMaskLibrary::load(libraryPath, QString());
    QCOMPARE(reloaded.entries.size(), 1);
    QCOMPARE(reloaded.entries.first().mask, QStringLiteral("?d?l"));
    QVERIFY(reloaded.entries.first().example.isEmpty());

    // An unused but invalid charset blocks the save: the stored entry is
    // unchanged.
    {
        const std::unique_ptr<MaskLibraryDialog> dialog = makeDialog();
        selectSeed(*dialog);
        edit(*dialog);
        dialog->findChild<QLineEdit *>(QStringLiteral("lineEdit_builder_charset1"))
            ->setText(QStringLiteral("?x"));
        QVERIFY(!dialog->findChild<QLabel *>(QStringLiteral("label_builder_validation"))
                     ->text()
                     .isEmpty());
        QVERIFY(
            !dialog->findChild<QPushButton *>(QStringLiteral("pushButton_builder_save_template"))
                 ->isEnabled());
    }
    reloaded = UserMaskLibrary::load(libraryPath, QString());
    QCOMPARE(reloaded.entries.size(), 1);
    QCOMPARE(reloaded.entries.first().mask, QStringLiteral("?d?l"));
}

void TestMainWindow::maskLibraryMutationBacksUpALossyLoad()
{
    TestEnvironment::useMissingHashcatPath();

    const QString libraryPath = StateFile::maskLibraryFilePath();
    QJsonObject seed;
    seed.insert(QStringLiteral("name"), QStringLiteral("Seed"));
    seed.insert(QStringLiteral("mask"), QStringLiteral("?d"));
    seed.insert(QStringLiteral("charsets"),
                QJsonArray{QStringLiteral("ab"), QString(), QString(), QString(), QString(),
                           QString(), QString(), QString()});
    QJsonObject broken;
    broken.insert(QStringLiteral("name"), QStringLiteral("Broken"));
    broken.insert(QStringLiteral("mask"), QStringLiteral("?x"));
    QJsonObject values;
    values.insert(QStringLiteral("entries"), QJsonArray{seed, broken});
    QJsonObject section;
    section.insert(QStringLiteral("version"), AppConstants::MaskLibrary::Version);
    section.insert(QStringLiteral("values"), values);
    QJsonObject sections;
    sections.insert(QString(AppConstants::FileSections::MaskLibrary), section);
    QJsonObject root;
    root.insert(QStringLiteral("sections"), sections);
    const QByteArray original = QJsonDocument(root).toJson(QJsonDocument::Indented);
    QVERIFY(TestEnvironment::writeFile(libraryPath, original));

    MainWindow window;
    Ui::MainWindow *ui = MainWindowTestAccess::ui(window);
    ui->comboBox_attack->setCurrentIndex(
        ui->comboBox_attack->findData(int(AttackMode::BruteForce)));
    const std::unique_ptr<MaskLibraryDialog> dialog =
        MainWindowTestAccess::makeMaskLibraryDialog(window);

    auto *note = dialog->findChild<QLabel *>(QStringLiteral("label_store_note"));
    if (note == nullptr) {
        QFAIL("label_store_note is missing");
    }
    QVERIFY(!note->isHidden());
    QVERIFY(note->text().contains(QStringLiteral("Broken")));
    QVERIFY(note->text().contains(QStringLiteral("backup")));

    auto *tree = dialog->findChild<QTreeWidget *>(QStringLiteral("treeWidget_templates"));
    QVERIFY(
        tree->findItems(QStringLiteral("Broken"), Qt::MatchExactly | Qt::MatchRecursive).isEmpty());
    const auto selectSeed = [tree] {
        const QList<QTreeWidgetItem *> items =
            tree->findItems(QStringLiteral("Seed"), Qt::MatchExactly | Qt::MatchRecursive);
        QVERIFY2(items.size() == 1, "Seed template is missing");
        tree->setCurrentItem(items.first());
    };
    MaskLibraryDialog *rawDialog = dialog.get();
    const auto save = [rawDialog] {
        rawDialog->findChild<QPushButton *>(QStringLiteral("pushButton_edit_template"))->click();
        rawDialog->findChild<QPushButton *>(QStringLiteral("pushButton_builder_save_template"))
            ->click();
    };

    // The first save backs up the original file, including the skipped entry.
    selectSeed();
    save();
    const QString backup = libraryPath + QStringLiteral(".bak");
    QVERIFY(QFile::exists(backup));
    QFile backupFile(backup);
    QVERIFY(backupFile.open(QIODevice::ReadOnly));
    QCOMPARE(backupFile.readAll(), original);
    QVERIFY(note->text().contains(QDir::toNativeSeparators(backup)));
    QVERIFY(!note->isHidden());

    const UserMaskLibrary::LoadResult reloaded = UserMaskLibrary::load(libraryPath, QString());
    QVERIFY(reloaded.notes.isEmpty());
    QVERIFY(!reloaded.lossy);
    QCOMPARE(reloaded.entries.size(), 1);
    QCOMPARE(reloaded.entries.first().mask, QStringLiteral("?d"));

    // Only the first overwrite of a lossy load takes a backup.
    selectSeed();
    save();
    QVERIFY(!QFile::exists(backup + QStringLiteral(".1")));
    QVERIFY(note->text().isEmpty());
    QVERIFY(note->isHidden());
}

int main(int argc, char *argv[])
{
    TestMainWindow test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/true);
}

#include "tst_mainwindow.moc"
