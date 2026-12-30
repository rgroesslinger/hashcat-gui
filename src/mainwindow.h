/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "attackmodeview.h"
#include "hashcatenvironment.h"
#include "hashcatoptions.h"
#include "hashcatrunner.h"
#include "launchvalidator.h"
#include "masklibrary.h"
#include "pathlistcontroller.h"
#include "potfilecheck.h"
#include "statefile.h"
#include "statewidgets.h"

#include <QAbstractButton>
#include <QJsonObject>
#include <QMainWindow>
#include <QShowEvent>
#include <array>
#include <memory>
#include <optional>

namespace Ui
{
class MainWindow;
}

class CommandController;
class HashTypeController;
class MaskController;
class PathListActions;
class QCheckBox;
class QLineEdit;
class SessionController;
struct LaunchMessage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Restores the session once; call between construction and show().
    void restoreSession();

    MainWindow(const MainWindow &) = delete;
    MainWindow &operator=(const MainWindow &) = delete;
    MainWindow(MainWindow &&) = delete;
    MainWindow &operator=(MainWindow &&) = delete;

protected:
    // The window cannot know its natural size before it is shown: the scroll
    // areas inside the tabs only report the content's final minimum once they
    // are polished. The one-shot fit to the content therefore happens here.
    void showEvent(QShowEvent *event) override;

private slots:
    // menu actions
    void settingsTriggered();
    void importTriggered();
    void exportTriggered();
    void importSettingsTriggered();
    void exportSettingsTriggered();
    void quitTriggered();
    void loadExampleSession(AttackMode mode);
    void resetSessionTriggered();
    void aboutQtTriggered();
    void aboutTriggered();
    void keyboardShortcutsTriggered();
    void identifyHashTriggered();
    void backendInfoTriggered();
    void potfileCheckTriggered();
    void potfileInspectorTriggered();

    // main-tab buttons
    void startClicked();
    void openHashFileClicked();
    void openOutfileClicked();
    void openPotfilePathClicked();
    void openCachePathClicked();

    // the PCFG, table and feed groups
    void addFeedClicked();

    // checkboxes / radio buttons
    // The cross-state half of the rules choice, on the radio pair.
    void updateRulesDependencies();

    // line edits
    void hashFileTextChanged(const QString &text);

    // rule-file buttons
    void openRulesFile1Clicked();
    void openRulesFile2Clicked();
    void openRulesFile3Clicked();

    // combobox
    void attackIndexChanged(int index);
    void hashTypeEditingFinished();

    void commandChanged();
    // The recipe row belongs to hash mode 4000 alone; the hash type combo
    // decides whether it exists.
    void updateHashTypeDependencies();
    void copyCommandToClipboard();
    // Copies the unencoded PowerShell script the launch would encode: the
    // same ProcessStartInfo text, for inspection or reuse outside the GUI.
    void copyPowerShellScript();

private:
    // The tests read the widget state through MainWindowTestAccess, the one
    // test seam; it keeps the private surface private instead of widening the
    // window's public API for the sake of tests.
    friend struct MainWindowTestAccess;

    Ui::MainWindow *ui;
    HashcatEnvironment m_hashcatEnvironment = HashcatEnvironment::fromSettings();

    // The command preview and option collection, owned before delete ui.
    std::unique_ptr<CommandController> m_commandController;
    std::unique_ptr<HashTypeController> m_hashTypeController;
    std::unique_ptr<SessionController> m_sessionController;

    // The widgets the serializer and the command wiring use. Filled once in
    // configureWidgets(); not every command widget is persisted and vice
    // versa, so the two callers still skip their own names.
    StateWidgetLists m_stateWidgets;

    // The attack mode's face on the form; constructed with the ui, applied
    // on every mode change and once per mode by the envelope measurement.
    AttackModeView m_attackModeView;

    // Destroyed before delete ui; see PathListController.
    std::unique_ptr<PathListController> m_wordlistList;
    std::unique_ptr<PathListController> m_pcfgRulesetList;
    std::unique_ptr<PathListController> m_tableList;
    std::unique_ptr<PathListController> m_feedArgumentList;
    std::unique_ptr<PathListActions> m_wordlistActions;
    std::unique_ptr<PathListActions> m_pcfgActions;
    std::unique_ptr<PathListActions> m_tableActions;
    std::unique_ptr<PathListActions> m_feedActions;

    // The last outfile name generated from an existing hash file, see
    // hashFileTextChanged(). It is not cleared when the user types a name of
    // their own: the field is only overwritten again while it still holds
    // this suggestion.
    QString m_suggestedOutfile;
    // A session restore/import/reset must not invent an outfile from the
    // restored hash input; see hashFileTextChanged().
    bool m_suppressOutfileSuggestion = false;

    // The constructor's halves: widget setup and the four connection groups.
    void configureWidgets();
    void initStateWidgets();
    void refreshHashcatEnvironment();
    void connectCommandSignals();
    void connectActionSignals();
    void connectListSignals();
    void connectDependencySignals();

    // One checkbox enables (or disables) its targets, applied at bind time.
    void bindEnabled(QAbstractButton *toggle, const QList<QWidget *> &targets);
    void bindDisabled(QAbstractButton *toggle, const QList<QWidget *> &targets);

    // The mask form, file pickers, advisory line and template store.
    std::unique_ptr<MaskController> m_maskController;

    // Fills the attack combo once, in the constructor; a settings change
    // must not refill it and reset the selected mode.
    void initAttackModes();
    // The shared refresh after the settings were saved or imported.
    void refreshAfterSettingsChange();
    // The example submenu is built once, in the constructor; adding the
    // actions on every settings refresh would duplicate them.
    void initExampleSessionMenu();
    void updateViewAttackMode();
    // --remove conflicts with --keep-guessing and Association mode; a restored
    // check stays enabled so it can be cleared.
    void updateRemoveKeepGuessing();

    [[nodiscard]] AttackMode currentAttackMode() const;

    // Validates the potfile form state and resolves the input and program.
    // Shows the user-facing error itself and returns false on refusal.
    bool preparePotfileQuery(const QString &title, PotfileQueryInput &input, QString &modeName,
                             QString &hashcatPath);

    // The Identify dialog's apply handler; false keeps the dialog open.
    bool applyIdentifiedHashType(int hashTypeId, const std::optional<QString> &input);

    // Presents what LaunchValidator::validate() reported
    void showLaunchError(const LaunchValidator::LaunchProblem &problem,
                         const LaunchValidator::LaunchContext &context);
    void showLaunchMessage(const LaunchMessage &message);
    // Puts focus on the field a validation error names, when there is one.
    void focusProblemField(const LaunchValidator::LaunchProblem &problem);
    // Actions that build or run a command wait while the hash-type list loads.
    void setHashTypeActionsBlocked(bool blocked);
    // Refuses a guarded action with a message while the list loads.
    [[nodiscard]] bool refuseWhileHashTypesLoad(const QString &title);

    // The wordlist, ruleset and table rows follow hashcat's working directory.
    void updatePathMonitorBasePaths();
    // The menu names as shown, for tooltips and messages that point to Settings.
    [[nodiscard]] QString fileMenuLabel() const;
    [[nodiscard]] QString settingsMenuLabel() const;

    // Reports an unusable session file and offers to rename it aside.
    void offerSessionFileRecovery(const QString &file, const QString &message);

    // Offers to restore the run of a blocked save from its sibling file.
    void offerRecoveredSession(const QString &file);

    // Renames a recovered file this build cannot use out of the save slot.
    void moveRecoveredSessionAside(const QString &file);

    // The largest minimum the attack tab needs across all modes; see the definition for wrapWidth.
    QSize attackModeEnvelope(int wrapWidth);

    // Gives the window the size its tabs need once, on the first show. The
    // attack tab contributes the envelope of all its modes, so changing modes
    // cannot introduce a scrollbar. See showEvent().
    void fitToContent();

    // The fit in showEvent() runs a single time; a later show (hide/restore)
    // must not move or resize a window the user has placed themselves.
    bool m_sizedToContent = false;

    // The read-only potfile query.
    std::unique_ptr<PotfileCheck> m_potfileCheck;

    // Tooltips restored after the hash-type load.
    QString m_startToolTip;
    QString m_copyToolTip;
    QString m_copyPowerShellToolTip;
    QString m_potfileCheckToolTip;
    QString m_removeToolTip;
};

#endif // MAINWINDOW_H
