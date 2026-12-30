/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "mainwindow.h"

#include "aboutdialog.h"
#include "appconstants.h"
#include "attackmodeview.h"
#include "backendinfodialog.h"
#include "charsetrows.h"
#include "commandbuilder.h"
#include "commandcontroller.h"
#include "dialogutils.h"
#include "examples.h"
#include "examplesession.h"
#include "feedsettings.h"
#include "fileutils.h"
#include "hashinput.h"
#include "hashtypecontroller.h"
#include "identifydialog.h"
#include "launchmessage.h"
#include "launchvalidator.h"
#include "maskcontroller.h"
#include "masklibrary.h"
#include "pathlistactions.h"
#include "pathlistcontroller.h"
#include "pathmonitor.h"
#include "potfileinspector.h"
#include "potfileresultsdialog.h"
#include "sessioncontroller.h"
#include "settingsdialog.h"
#include "settingsmanager.h"
#include "shortcutsdialog.h"
#include "statefile.h"
#include "statewidgets.h"
#include "terminalcatalog.h"
#include "ui_mainwindow.h"

#include <QAbstractButton>
#include <QAction>
#include <QClipboard>
#include <QCompleter>
#include <QCursor>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QIcon>
#include <QIntValidator>
#include <QKeySequence>
#include <QLayout>
#include <QMap>
#include <QMenu>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QTimer>
#include <QToolTip>

#include <array>
#include <utility>

namespace
{
// A hidden tab page keeps stale layout minima until its layouts have run at
// least once. Walk the page bottom-up so every nested group box and layout
// resolves its minimum before the page layout sums them up.
void activateLayouts(QWidget *widget)
{
    widget->ensurePolished();
    const QList<QWidget *> children =
        widget->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *child : children) {
        activateLayouts(child);
    }
    if (QLayout *layout = widget->layout()) {
        layout->invalidate();
        layout->activate();
    }
}

// A menu path names the entry, not the action: the ellipsis of an entry that
// opens a dialog is not part of "File → Settings", and neither is the
// mnemonic marker (the titles read "&File" so Alt+F can reach them).
QString menuPath(const QString &text)
{
    QString path = text;
    if (path.endsWith(QStringLiteral("…"))) {
        path.chop(1);
    }
    return path.remove(QLatin1Char('&')).trimmed();
}

// The default comes from the setting table, like every other setting.
bool showLaunchCommand()
{
    return SettingsManager::instance().getKey<bool>(
        AppConstants::SettingsKeys::ShowLaunchCommand,
        AppConstants::SettingsKeys::defaultOf<bool>(AppConstants::SettingsKeys::ShowLaunchCommand));
}

// Shared construction for the repeated option shapes.
QRegularExpressionValidator *makeValidator(QLatin1StringView shape, QWidget *parent)
{
    return new QRegularExpressionValidator(QRegularExpression(QString(shape)), parent);
}

} // namespace

QString MainWindow::fileMenuLabel() const
{
    return menuPath(ui->menuFile->menuAction()->text());
}

QString MainWindow::settingsMenuLabel() const
{
    return menuPath(ui->actionSettings->text());
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), m_attackModeView(*ui)
{
    ui->setupUi(this);
    m_potfileCheck = std::make_unique<PotfileCheck>(this);

    configureWidgets();
    m_maskController = std::make_unique<MaskController>(*ui, m_hashcatEnvironment, this);
    m_commandController =
        std::make_unique<CommandController>(*ui, m_stateWidgets, this, m_hashcatEnvironment);
    m_maskController->setCommandPreviewProvider([this](const MaskLibrary::Preset &preset) {
        return m_commandController->previewTextForPreset(preset);
    });
    m_hashTypeController =
        std::make_unique<HashTypeController>(*ui, *m_commandController, this, m_hashcatEnvironment);
    m_sessionController = std::make_unique<SessionController>(
        *ui, m_stateWidgets, *m_commandController, *m_hashTypeController, this);
    connect(m_hashTypeController.get(), &HashTypeController::busyChanged, this,
            &MainWindow::setHashTypeActionsBlocked);
    connect(m_hashTypeController.get(), &HashTypeController::warningRequested, this,
            [this](const QString &title, const QString &text, bool richText) {
                if (!richText) {
                    showPlainMessage(this, QMessageBox::Warning, title, text);
                    return;
                }
                QMessageBox box(QMessageBox::Warning, title, text, QMessageBox::Ok, this);
                box.setTextFormat(Qt::RichText);
                box.exec();
            });

    auto &settings = SettingsManager::instance();

    initAttackModes();
    m_sessionController->captureDefaults();
    connect(m_sessionController.get(), &SessionController::warningRequested, this,
            [this](const QString &title, const QString &text) {
                showPlainMessage(this, QMessageBox::Warning, title, text);
            });
    connect(m_sessionController.get(), &SessionController::recoveryRequested, this,
            &MainWindow::offerSessionFileRecovery);
    connect(m_sessionController.get(), &SessionController::recoveredSessionRequested, this,
            &MainWindow::offerRecoveredSession);
    connect(m_sessionController.get(), &SessionController::bulkApplyChanged, this,
            [this](bool applying) {
                m_suppressOutfileSuggestion = applying;
                // The feedback must not report half-restored widgets; the
                // false edge is emitted after the whole bulk write.
                if (m_maskController) {
                    m_maskController->setSuppressFeedback(applying);
                }
                for (PathListController *list : {m_wordlistList.get(), m_pcfgRulesetList.get(),
                                                 m_tableList.get(), m_feedArgumentList.get()}) {
                    if (list) {
                        list->setBulkApply(applying);
                    }
                }
                if (!applying && m_maskController) {
                    m_maskController->updateFeedback();
                }
            });
    initExampleSessionMenu();
    updateViewAttackMode();
    // The hash type list arrives asynchronously, but the recipe row can only
    // be hidden for the empty combo; every later change comes through the
    // connection set up below.
    updateHashTypeDependencies();
    m_hashTypeController->reload(fileMenuLabel(), settingsMenuLabel());

    /* ---------- save the session on quit ---------- */
    connect(qApp, &QCoreApplication::aboutToQuit, m_sessionController.get(),
            &SessionController::saveAtShutdown);

    connectCommandSignals();
    connectActionSignals();
    connectListSignals();
    connectDependencySignals();

    /* ---------- show Settings if hashcatPath not set ---------- */
    if (settings.getKey<QString>(AppConstants::SettingsKeys::HashcatPath).isEmpty()) {
        QMetaObject::invokeMethod(this, &MainWindow::settingsTriggered, Qt::QueuedConnection);
    }
}

// Every widget whose value the session stores or the command preview reads.
// The order matches the old tree walk, so wrong-type notes do not move.
void MainWindow::initStateWidgets()
{
    m_stateWidgets.lineEdits = {
        ui->lineEdit_session,
        ui->lineEdit_skip,
        ui->lineEdit_limit,
        ui->lineEdit_cache_path,
        ui->lineEdit_cpu_affinity,
        ui->lineEdit_backend_devices,
        ui->lineEdit_opencl_device_types,
        ui->lineEdit_outfile,
        ui->lineEdit_outfile_format,
        ui->lineEdit_potfile_path,
        ui->lineEdit_hashfile,
        ui->lineEdit_hash_recipe,
        ui->lineEdit_encoding_from,
        ui->lineEdit_encoding_to,
        ui->lineEdit_association_settings,
        ui->lineEdit_pcfg_ruleset_name,
        ui->lineEdit_pcfg_scale,
        ui->lineEdit_pcfg_costmax,
        ui->lineEdit_pcfg_weights,
        ui->lineEdit_pcfg_threads,
        ui->lineEdit_pcfg_kbits,
        ui->lineEdit_pcfg_maxword,
        ui->lineEdit_pcfg_maxgain,
        ui->lineEdit_pcfg_walk,
        ui->lineEdit_pcfg_mask,
        ui->lineEdit_pcfg_contains,
        ui->lineEdit_pcfg_extra,
        ui->lineEdit_table_identity,
        ui->lineEdit_table_template,
        ui->lineEdit_table_single,
        ui->lineEdit_table_cap,
        ui->lineEdit_table_maxperm,
        ui->lineEdit_table_extra,
        ui->lineEdit_feed,
        ui->lineEdit_feed_argument,
        ui->lineEdit_prince_pw_min,
        ui->lineEdit_prince_pw_max,
        ui->lineEdit_prince_elem_cnt_min,
        ui->lineEdit_prince_elem_cnt_max,
        ui->lineEdit_prince_wl_max,
        ui->lineEdit_prince_kbits,
        ui->lineEdit_prince_extra,
        ui->lineEdit_tokenmask_pw_min,
        ui->lineEdit_tokenmask_pw_max,
        ui->lineEdit_tokenmask_extra,
        ui->lineEdit_rulesfile_1,
        ui->lineEdit_rulesfile_2,
        ui->lineEdit_rulesfile_3,
        ui->lineEdit_rule_left,
        ui->lineEdit_rule_right,
        ui->lineEdit_mask,
        ui->lineEdit_custom_charset1,
        ui->lineEdit_custom_charset2,
        ui->lineEdit_custom_charset3,
        ui->lineEdit_custom_charset4,
        ui->lineEdit_custom_charset5,
        ui->lineEdit_custom_charset6,
        ui->lineEdit_custom_charset7,
        ui->lineEdit_custom_charset8,
        ui->lineEdit_command,
    };

    m_stateWidgets.checkBoxes = {
        ui->checkBox_status,           ui->checkBox_force,
        ui->checkBox_optimized_kernel, ui->checkBox_speed_only,
        ui->checkBox_hwmon_temp_abort, ui->checkBox_outfile,
        ui->checkBox_outfile_json,     ui->checkBox_potfile_disable,
        ui->checkBox_hex_salt,         ui->checkBox_remove,
        ui->checkBox_ignoreusername,   ui->checkBox_keep_guessing,
        ui->checkBox_hex_wordlist,     ui->checkBox_prince_wl_dist_len,
        ui->checkBox_rules_concat,     ui->checkBox_rulesfile_1,
        ui->checkBox_rulesfile_2,      ui->checkBox_rulesfile_3,
        ui->checkBox_increment,        ui->checkBox_increment_inverse,
        ui->checkBox_custom_charset1,  ui->checkBox_custom_charset2,
        ui->checkBox_custom_charset3,  ui->checkBox_custom_charset4,
        ui->checkBox_custom_charset5,  ui->checkBox_custom_charset6,
        ui->checkBox_custom_charset7,  ui->checkBox_custom_charset8,
        ui->checkBox_hex_charset,
    };

    m_stateWidgets.comboBoxes = {
        ui->comboBox_attack,
        ui->comboBox_hash_type,
    };

    m_stateWidgets.radioButtons = {
        ui->radioButton_use_rules_file,
        ui->radioButton_generate_rules,
    };

    m_stateWidgets.spinBoxes = {
        ui->spinBox_runtime,        ui->spinBox_status_timer,  ui->spinBox_hwmon_temp_abort,
        ui->spinBox_generate_rules, ui->spinBox_increment_min, ui->spinBox_increment_max,
    };

    // The form has no double spin box; the list stays explicit for the next one.
    m_stateWidgets.doubleSpinBoxes = {};

    m_stateWidgets.listWidgets = {
        ui->listWidget_wordlist,
        ui->listWidget_pcfg_rulesets,
        ui->listWidget_tables,
        ui->listWidget_feed_arguments,
    };
}

// The widgets' own setup: the completer, the list controllers, the input
// validators and the help tooltips. No command wiring here.
void MainWindow::configureWidgets()
{
    initStateWidgets();

    // The hash type list is searchable through a completer. It must be editable
    // before the completer is set - a completer on a non-editable combo is
    // refused - and NoInsert keeps a name the completer does not match from
    // becoming the selection, so the current id is always a real one.
    ui->comboBox_hash_type->setEditable(true);
    ui->comboBox_hash_type->setInsertPolicy(QComboBox::NoInsert);
    QCompleter *hashTypeCompleter = ui->comboBox_hash_type->completer();
    hashTypeCompleter->setCompletionMode(QCompleter::PopupCompletion);
    hashTypeCompleter->setFilterMode(Qt::MatchContains);
    hashTypeCompleter->setCaseSensitivity(Qt::CaseInsensitive);

    // NoInsert leaves an unmatched name in the editor but not as a selection.
    // Reset it so the visible mode matches the id the command uses.
    connect(ui->comboBox_hash_type->lineEdit(), &QLineEdit::editingFinished, this,
            &MainWindow::hashTypeEditingFinished);

    // The combo's normal-state tooltip: what Auto-detect does and that the
    // list is searchable. The controller restores this text after a load.
    ui->comboBox_hash_type->setToolTip(
        tr("The hash algorithm (-m). Auto-detect omits -m and needs exactly one matching mode. "
           "Type to search the list."));

    // Keep the .ui tooltips for the restore after loading.
    m_startToolTip = ui->pushButton_start->toolTip();
    m_copyToolTip = ui->pushButton_copy_clipboard->toolTip();
    m_copyPowerShellToolTip = ui->actionCopyPowerShellScript->toolTip();
    m_potfileCheckToolTip = ui->actionPotfileCheck->toolTip();
    m_removeToolTip = ui->checkBox_remove->toolTip();

    // The path rows say what they are at a glance: a file, a folder, or the
    // warning of a path hashcat cannot use. The style owns the pixmaps, and
    // the rows are compared by icon key, so these are asked for once.
    const QIcon fileIcon = style()->standardIcon(QStyle::SP_FileIcon);
    const QIcon folderIcon = style()->standardIcon(QStyle::SP_DirIcon);
    const QIcon warningIcon = style()->standardIcon(QStyle::SP_MessageBoxWarning);

    // One controller per argument list: the rows, their checked state and
    // the monitor decoration. They are destroyed before delete ui, see the
    // destructor.
    m_wordlistList =
        std::make_unique<PathListController>(ui->listWidget_wordlist, PathMonitor::Kind::Wordlist,
                                             fileIcon, folderIcon, warningIcon, nullptr);
    m_pcfgRulesetList =
        std::make_unique<PathListController>(ui->listWidget_pcfg_rulesets, PathMonitor::Kind::Pcfg,
                                             fileIcon, folderIcon, warningIcon, nullptr);
    m_tableList =
        std::make_unique<PathListController>(ui->listWidget_tables, PathMonitor::Kind::Table,
                                             fileIcon, folderIcon, warningIcon, nullptr);
    m_feedArgumentList =
        std::make_unique<PathListController>(ui->listWidget_feed_arguments, nullptr);

    m_wordlistActions = std::make_unique<PathListActions>(
        *m_wordlistList, ui->listWidget_wordlist, ui->pushButton_add_wordlist,
        ui->pushButton_add_wordlist_folder, ui->pushButton_remove_wordlist,
        ui->toolButton_wordlist_move_up, ui->toolButton_wordlist_move_down, tr("Add wordlists"),
        tr("Add wordlist folder"), tr("Remove selected wordlists"), this);
    m_wordlistActions->enableRowButtonsOnSelection();

    m_pcfgActions = std::make_unique<PathListActions>(
        *m_pcfgRulesetList, ui->listWidget_pcfg_rulesets, ui->pushButton_open_pcfg_ruleset,
        ui->pushButton_open_pcfg_ruleset_folder, ui->pushButton_remove_pcfg_ruleset,
        ui->toolButton_pcfg_ruleset_up, ui->toolButton_pcfg_ruleset_down, tr("Add rulesets"),
        tr("Add ruleset folder"), tr("Remove selected PCFG rulesets"), this);
    m_pcfgActions->enableRowButtonsOnSelection();
    m_pcfgActions->bindNameField(ui->lineEdit_pcfg_ruleset_name,
                                 ui->pushButton_add_pcfg_ruleset_name);

    m_tableActions = std::make_unique<PathListActions>(
        *m_tableList, ui->listWidget_tables, ui->pushButton_open_table, nullptr,
        ui->pushButton_remove_table, ui->toolButton_table_up, ui->toolButton_table_down,
        tr("Add tables"), QString(), tr("Remove selected tables"), this);
    m_tableActions->enableRowButtonsOnSelection();

    m_feedActions = std::make_unique<PathListActions>(
        *m_feedArgumentList, ui->listWidget_feed_arguments, nullptr, nullptr,
        ui->pushButton_remove_feed_argument, ui->toolButton_feed_argument_up,
        ui->toolButton_feed_argument_down, QString(), QString(),
        tr("Remove selected feed arguments"), this);
    m_feedActions->enableRowButtonsOnSelection();
    m_feedActions->bindArgumentField(ui->lineEdit_feed_argument, ui->pushButton_add_feed_argument);

    // -s and -l take a plain number; a digit-only validator keeps a value
    // hashcat would refuse to start from ever reaching the command line.
    ui->lineEdit_skip->setValidator(
        makeValidator(AppConstants::Validation::Digits, ui->lineEdit_skip));
    ui->lineEdit_limit->setValidator(
        makeValidator(AppConstants::Validation::Digits, ui->lineEdit_limit));

    // -D 3 (the accelerators) is gone with hashcat 8.0.0. The field was free
    // text, so a 3 typed here only failed after the launch, in the terminal;
    // the validator keeps the accepted device types where the user sees it.
    ui->lineEdit_opencl_device_types->setValidator(
        makeValidator(AppConstants::Validation::DeviceTypes, ui->lineEdit_opencl_device_types));

    // --outfile-format is free text, but hashcat takes only 1..6 in a comma
    // separated list. The launch check repeats this for values a session set.
    ui->lineEdit_outfile_format->setValidator(
        makeValidator(AppConstants::Validation::OutfileFormatList, ui->lineEdit_outfile_format));

    // The settings of the PCFG and table feeds, which hashcat parses itself
    // - and only after it has set up the backend devices, long after the
    // preview is gone. The ranges a spin box would hold stay line edits
    // (the feed also takes its defaults, which no spin box can show), so
    // they get validators of their own.
    ui->lineEdit_pcfg_scale->setValidator(new QIntValidator(1, 64, ui->lineEdit_pcfg_scale));
    ui->lineEdit_pcfg_costmax->setValidator(new QIntValidator(1, 64, ui->lineEdit_pcfg_costmax));
    ui->lineEdit_pcfg_threads->setValidator(new QIntValidator(0, 16, ui->lineEdit_pcfg_threads));
    ui->lineEdit_pcfg_kbits->setValidator(new QIntValidator(0, 27, ui->lineEdit_pcfg_kbits));
    ui->lineEdit_pcfg_walk->setValidator(new QIntValidator(0, 1, ui->lineEdit_pcfg_walk));

    // The PRINCE and token-mask feeds have the same delayed-validation problem
    // as PCFG/table, so their numeric fields get the same guards.
    ui->lineEdit_prince_pw_min->setValidator(new QIntValidator(1, 32, ui->lineEdit_prince_pw_min));
    ui->lineEdit_prince_pw_max->setValidator(new QIntValidator(1, 32, ui->lineEdit_prince_pw_max));
    ui->lineEdit_prince_elem_cnt_min->setValidator(
        new QIntValidator(1, 32, ui->lineEdit_prince_elem_cnt_min));
    ui->lineEdit_prince_elem_cnt_max->setValidator(
        new QIntValidator(0, 32, ui->lineEdit_prince_elem_cnt_max));
    ui->lineEdit_prince_wl_max->setValidator(
        makeValidator(AppConstants::Validation::Digits, ui->lineEdit_prince_wl_max));
    ui->lineEdit_prince_kbits->setValidator(new QIntValidator(4, 31, ui->lineEdit_prince_kbits));
    ui->lineEdit_tokenmask_pw_min->setValidator(
        new QIntValidator(0, 256, ui->lineEdit_tokenmask_pw_min));
    ui->lineEdit_tokenmask_pw_max->setValidator(
        new QIntValidator(0, 256, ui->lineEdit_tokenmask_pw_max));

    // The shapes that are not a plain integer range: the colon separated
    // weights list, maxword's multiple of 16, the dot separated decimal and
    // the boolean flags of the table feed.
    const auto feedShapes = std::to_array<std::pair<QLineEdit *, QLatin1StringView>>({
        {ui->lineEdit_pcfg_weights, AppConstants::Validation::WeightsList},
        {ui->lineEdit_pcfg_maxword, AppConstants::Validation::MaxwordValue},
        {ui->lineEdit_pcfg_maxgain, AppConstants::Validation::DecimalNumber},
        {ui->lineEdit_table_identity, AppConstants::Validation::BinaryFlag},
        {ui->lineEdit_table_template, AppConstants::Validation::BinaryFlag},
        {ui->lineEdit_table_single, AppConstants::Validation::BinaryFlag},
    });
    for (const auto &[edit, shape] : feedShapes) {
        edit->setValidator(makeValidator(shape, edit));
    }
    // cap and maxperm reach beyond every Qt integer type (0…0xffffffff and a
    // full u64); the digits are filtered here, the bounds in validateOptions.
    ui->lineEdit_table_cap->setValidator(
        makeValidator(AppConstants::Validation::Digits, ui->lineEdit_table_cap));
    ui->lineEdit_table_maxperm->setValidator(
        makeValidator(AppConstants::Validation::Digits, ui->lineEdit_table_maxperm));

    /* ---------- help tooltips: translatable label + fixed reference tables -- */
    const QString charsetTip =
        tr("Use ?1–?8 in a mask to insert a custom charset.\n"
           "A mask is used by Brute-force, the hybrid modes and PCFG’s mask= setting.\n"
           "In PCFG a custom charset needs mask=; a charset the mask does not reference "
           "is ignored.\n"
           "In the Token Mask mode each custom charset holds whole tokens: a value naming "
           "a file is one token per line, anything else is an inline set.")
        + QLatin1String("\n\n") + tr("Built-in charsets:") + QLatin1String("\n\n")
        + MaskLibrary::charsetReference();
    ui->label_mask_feedback->setTextFormat(Qt::PlainText);
    ui->lineEdit_mask->setToolTip(tr("Password candidate mask.\n"
                                     "?1–?8 insert a custom charset, "
                                     "?w inserts the wordlist word and ?q a second wordlist word "
                                     "in the Hybrid (mask + ?w/?q) mode.\n"
                                     "In Token Mask a mask position holds one token from its "
                                     "charset instead of one byte.\n"
                                     "In modes that read mask files, a value naming an existing "
                                     "file is read as a mask file; Token Mask refuses one.")
                                  + QLatin1String("\n\n") + charsetTip);
    for (QLineEdit *edit : charsetRows(*ui).edits) {
        edit->setToolTip(charsetTip);
    }

    const QString outfileFormatTip =
        tr("Outfile format to use, comma-separated with no spaces.\nDefault: 1,2")
        + QLatin1String("\n\n") + QString::fromUtf8(AppConstants::HelpText::OutfileFormats);
    ui->lineEdit_outfile_format->setToolTip(outfileFormatTip);

    const QString encodingTip = tr("Common encodings:") + QLatin1String("\n\n")
                                + QString::fromUtf8(AppConstants::HelpText::CommonEncodings);
    ui->lineEdit_encoding_from->setToolTip(tr("Force the internal wordlist encoding from this "
                                              "code. Leave empty to let hashcat decide.")
                                           + QLatin1String("\n\n") + encodingTip);
    ui->lineEdit_encoding_to->setToolTip(
        tr("Force the internal wordlist encoding to this code. Leave empty to let hashcat decide.")
        + QLatin1String("\n\n") + encodingTip);

    const QString deviceTypeTip = tr("OpenCL device types to use, separated by commas.")
                                  + QLatin1String("\n\n")
                                  + QString::fromUtf8(AppConstants::HelpText::OpenClDeviceTypes);
    ui->lineEdit_opencl_device_types->setToolTip(deviceTypeTip);

    // Associate each caption with its field: clicking the label focuses the
    // field and screen readers announce the pair, as in the Settings dialog.
    const auto buddies = std::to_array<std::pair<QLabel *, QWidget *>>({
        {ui->label_hashfile, ui->lineEdit_hashfile},
        {ui->label_attack_mode, ui->comboBox_attack},
        {ui->label_hash_type, ui->comboBox_hash_type},
        {ui->label_hash_recipe, ui->lineEdit_hash_recipe},
        {ui->label_encoding_from, ui->lineEdit_encoding_from},
        {ui->label_encoding_to, ui->lineEdit_encoding_to},
        {ui->label_association_settings, ui->lineEdit_association_settings},
        {ui->label_pcfg_ruleset_name, ui->lineEdit_pcfg_ruleset_name},
        {ui->label_pcfg_scale, ui->lineEdit_pcfg_scale},
        {ui->label_pcfg_costmax, ui->lineEdit_pcfg_costmax},
        {ui->label_pcfg_weights, ui->lineEdit_pcfg_weights},
        {ui->label_pcfg_threads, ui->lineEdit_pcfg_threads},
        {ui->label_pcfg_kbits, ui->lineEdit_pcfg_kbits},
        {ui->label_pcfg_maxword, ui->lineEdit_pcfg_maxword},
        {ui->label_pcfg_maxgain, ui->lineEdit_pcfg_maxgain},
        {ui->label_pcfg_walk, ui->lineEdit_pcfg_walk},
        {ui->label_pcfg_mask, ui->lineEdit_pcfg_mask},
        {ui->label_pcfg_contains, ui->lineEdit_pcfg_contains},
        {ui->label_pcfg_extra, ui->lineEdit_pcfg_extra},
        {ui->label_table_identity, ui->lineEdit_table_identity},
        {ui->label_table_template, ui->lineEdit_table_template},
        {ui->label_table_single, ui->lineEdit_table_single},
        {ui->label_table_cap, ui->lineEdit_table_cap},
        {ui->label_table_maxperm, ui->lineEdit_table_maxperm},
        {ui->label_table_extra, ui->lineEdit_table_extra},
        {ui->label_prince_pw_min, ui->lineEdit_prince_pw_min},
        {ui->label_prince_pw_max, ui->lineEdit_prince_pw_max},
        {ui->label_prince_elem_cnt_min, ui->lineEdit_prince_elem_cnt_min},
        {ui->label_prince_elem_cnt_max, ui->lineEdit_prince_elem_cnt_max},
        {ui->label_prince_wl_max, ui->lineEdit_prince_wl_max},
        {ui->label_prince_kbits, ui->lineEdit_prince_kbits},
        {ui->label_prince_extra, ui->lineEdit_prince_extra},
        {ui->label_tokenmask_pw_min, ui->lineEdit_tokenmask_pw_min},
        {ui->label_tokenmask_pw_max, ui->lineEdit_tokenmask_pw_max},
        {ui->label_tokenmask_extra, ui->lineEdit_tokenmask_extra},
        {ui->label_feed, ui->lineEdit_feed},
        {ui->label_feed_argument, ui->lineEdit_feed_argument},
        {ui->label_rule_left, ui->lineEdit_rule_left},
        {ui->label_rule_right, ui->lineEdit_rule_right},
        {ui->label_increment_min, ui->spinBox_increment_min},
        {ui->label_increment_max, ui->spinBox_increment_max},
        {ui->label_session, ui->lineEdit_session},
        {ui->label_runtime, ui->spinBox_runtime},
        {ui->label_skip, ui->lineEdit_skip},
        {ui->label_limit, ui->lineEdit_limit},
        {ui->label_cache_path, ui->lineEdit_cache_path},
        {ui->label_cpu_affinity, ui->lineEdit_cpu_affinity},
        {ui->label_backend_devices, ui->lineEdit_backend_devices},
        {ui->label_opencl_device_types, ui->lineEdit_opencl_device_types},
        {ui->label_outfile_format, ui->lineEdit_outfile_format},
        {ui->label_potfile_path, ui->lineEdit_potfile_path},
    });
    for (const auto &[label, field] : buddies) {
        label->setBuddy(field);
    }

    // Qt has no copy icon among its standard pixmaps. Use the platform's copy
    // symbol where there is an icon theme, and a text document everywhere else.
    ui->pushButton_copy_clipboard->setIcon(QIcon::fromTheme(
        QStringLiteral("edit-copy"), style()->standardIcon(QStyle::SP_FileDialogDetailedView)));

    // An icon-only button collapses below the icon on some styles; keep a
    // square that holds the fallback document icon.
    const int copySide = style()->pixelMetric(QStyle::PM_SmallIconSize)
                         + (2 * style()->pixelMetric(QStyle::PM_ButtonMargin));
    ui->pushButton_copy_clipboard->setMinimumSize(copySide, copySide);

    ui->pushButton_start->setShortcut(QKeySequence(QStringLiteral("Ctrl+Return")));
    ui->pushButton_copy_clipboard->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")));

    // Ctrl+PgUp/Ctrl+PgDn switch the Attack and General tabs.
    const auto switchTab = [this](int delta) {
        const int count = ui->tabWidget_main->count();
        if (count == 0) {
            return;
        }
        const int index = (ui->tabWidget_main->currentIndex() + delta + count) % count;
        ui->tabWidget_main->setCurrentIndex(index);
    };
    auto *nextTab = new QAction(tr("Next tab"), this);
    nextTab->setShortcut(QKeySequence(QStringLiteral("Ctrl+PgDown")));
    nextTab->setShortcutContext(Qt::WindowShortcut);
    nextTab->setProperty("shortcutGroup", tr("Navigation"));
    nextTab->setProperty("shortcutGroupOrder", AppConstants::Presentation::ShortcutGroupNavigation);
    connect(nextTab, &QAction::triggered, this, [switchTab] { switchTab(1); });
    addAction(nextTab);

    auto *previousTab = new QAction(tr("Previous tab"), this);
    previousTab->setShortcut(QKeySequence(QStringLiteral("Ctrl+PgUp")));
    previousTab->setShortcutContext(Qt::WindowShortcut);
    previousTab->setProperty("shortcutGroup", tr("Navigation"));
    previousTab->setProperty("shortcutGroupOrder",
                             AppConstants::Presentation::ShortcutGroupNavigation);
    connect(previousTab, &QAction::triggered, this, [switchTab] { switchTab(-1); });
    addAction(previousTab);

    updatePathMonitorBasePaths();

#ifndef NDEBUG
    Q_ASSERT_X(stateWidgetNames(m_stateWidgets) == stateWidgetNames(collectStateWidgets(this)),
               "MainWindow", "the widget registry does not match the window");
#endif
}

void MainWindow::updatePathMonitorBasePaths()
{
    const QString hashcatPath = m_hashcatEnvironment.resolvedPath();
    m_wordlistList->setHashcatPath(hashcatPath);
    m_pcfgRulesetList->setHashcatPath(hashcatPath);
    m_tableList->setHashcatPath(hashcatPath);
}

// The command preview and its generic widget connections live in the
// controller; these two also drive other parts of the form.
void MainWindow::connectCommandSignals()
{
    connect(ui->lineEdit_hashfile, &QLineEdit::textChanged, this, &MainWindow::hashFileTextChanged);
    connect(ui->comboBox_hash_type, &QComboBox::currentIndexChanged, this,
            &MainWindow::updateHashTypeDependencies);
}

void MainWindow::connectActionSignals()
{
    /* ---------- menu actions ---------- */
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::aboutTriggered);
    connect(ui->actionKeyboardShortcuts, &QAction::triggered, this,
            &MainWindow::keyboardShortcutsTriggered);
    connect(ui->actionResetSession, &QAction::triggered, this, &MainWindow::resetSessionTriggered);
    connect(ui->actionQuit, &QAction::triggered, this, &MainWindow::quitTriggered);
    connect(ui->actionExportSession, &QAction::triggered, this, &MainWindow::exportTriggered);
    connect(ui->actionImportSession, &QAction::triggered, this, &MainWindow::importTriggered);
    connect(ui->actionImportSettings, &QAction::triggered, this,
            &MainWindow::importSettingsTriggered);
    connect(ui->actionExportSettings, &QAction::triggered, this,
            &MainWindow::exportSettingsTriggered);
    connect(ui->actionSettings, &QAction::triggered, this, &MainWindow::settingsTriggered);
    connect(ui->actionAboutQt, &QAction::triggered, this, &MainWindow::aboutQtTriggered);
    connect(ui->actionCopyPowerShellScript, &QAction::triggered, this,
            &MainWindow::copyPowerShellScript);
    connect(ui->actionIdentifyHash, &QAction::triggered, this, &MainWindow::identifyHashTriggered);
    connect(ui->actionBackendInfo, &QAction::triggered, this, &MainWindow::backendInfoTriggered);
    connect(ui->actionPotfileCheck, &QAction::triggered, this, &MainWindow::potfileCheckTriggered);
    connect(ui->actionPotfileInspector, &QAction::triggered, this,
            &MainWindow::potfileInspectorTriggered);

    /* ---------- stand-alone widgets ---------- */
    connect(ui->pushButton_open_hashfile, &QPushButton::clicked, this,
            &MainWindow::openHashFileClicked);
    connect(ui->pushButton_open_outfile, &QPushButton::clicked, this,
            &MainWindow::openOutfileClicked);
    connect(ui->pushButton_open_potfile_path, &QPushButton::clicked, this,
            &MainWindow::openPotfilePathClicked);
    connect(ui->pushButton_open_cache_path, &QPushButton::clicked, this,
            &MainWindow::openCachePathClicked);
    connect(ui->pushButton_start, &QPushButton::clicked, this, &MainWindow::startClicked);
    connect(ui->pushButton_copy_clipboard, &QPushButton::clicked, this,
            &MainWindow::copyCommandToClipboard);
}

void MainWindow::connectListSignals()
{
    // The controllers announce every command-relevant row change.
    for (PathListController *controller : {m_wordlistList.get(), m_pcfgRulesetList.get(),
                                           m_tableList.get(), m_feedArgumentList.get()}) {
        connect(controller, &PathListController::changed, this, &MainWindow::commandChanged);
    }

    connect(ui->pushButton_open_feed, &QPushButton::clicked, this, &MainWindow::addFeedClicked);
}

void MainWindow::connectDependencySignals()
{
    // The radios and the file boxes all feed the same predicate, so one slot
    // owns the whole rules choice - see updateRulesDependencies().
    connect(ui->checkBox_rulesfile_1, &QCheckBox::toggled, this,
            &MainWindow::updateRulesDependencies);
    connect(ui->checkBox_rulesfile_2, &QCheckBox::toggled, this,
            &MainWindow::updateRulesDependencies);
    connect(ui->checkBox_rulesfile_3, &QCheckBox::toggled, this,
            &MainWindow::updateRulesDependencies);
    bindEnabled(ui->radioButton_generate_rules, {ui->spinBox_generate_rules});
    connect(ui->radioButton_use_rules_file, &QRadioButton::toggled, this,
            &MainWindow::updateRulesDependencies);
    connect(ui->radioButton_generate_rules, &QRadioButton::toggled, this,
            &MainWindow::updateRulesDependencies);
    updateRulesDependencies();

    connect(ui->pushButton_open_rulesfile_1, &QPushButton::clicked, this,
            &MainWindow::openRulesFile1Clicked);
    connect(ui->pushButton_open_rulesfile_2, &QPushButton::clicked, this,
            &MainWindow::openRulesFile2Clicked);
    connect(ui->pushButton_open_rulesfile_3, &QPushButton::clicked, this,
            &MainWindow::openRulesFile3Clicked);

    // A custom charset field is only editable while its box is checked.
    {
        const CharsetRows rows = charsetRows(*ui);
        for (std::size_t i = 0; i < rows.boxes.size(); ++i) {
            bindEnabled(rows.boxes.at(i), {rows.edits.at(i), rows.browse.at(i)});
        }
    }
    m_maskController->connectSignals();

    // JSON and the format field depend on the outfile itself.
    const auto updateOutfileFields = [this] {
        const bool outfile = ui->checkBox_outfile->isChecked();
        const bool json = ui->checkBox_outfile_json->isChecked();
        ui->lineEdit_outfile->setEnabled(outfile);
        ui->pushButton_open_outfile->setEnabled(outfile);
        ui->checkBox_outfile_json->setEnabled(outfile);
        ui->lineEdit_outfile_format->setEnabled(outfile && !json);
    };
    connect(ui->checkBox_outfile, &QAbstractButton::toggled, this, updateOutfileFields);
    connect(ui->checkBox_outfile_json, &QAbstractButton::toggled, this, updateOutfileFields);
    updateOutfileFields();
    // Exclusive like JSON and the format; the builder drops the path.
    bindDisabled(ui->checkBox_potfile_disable, {ui->label_potfile_path, ui->lineEdit_potfile_path,
                                                ui->pushButton_open_potfile_path});

    connect(ui->checkBox_remove, &QCheckBox::toggled, this, &MainWindow::updateRemoveKeepGuessing);
    connect(ui->checkBox_keep_guessing, &QCheckBox::toggled, this,
            &MainWindow::updateRemoveKeepGuessing);
    updateRemoveKeepGuessing();

    // The option dependencies that follow a checkbox, not the attack mode.
    bindEnabled(ui->checkBox_increment,
                {ui->label_increment_min, ui->spinBox_increment_min, ui->label_increment_max,
                 ui->spinBox_increment_max, ui->checkBox_increment_inverse});
    bindEnabled(ui->checkBox_status, {ui->spinBox_status_timer});
    bindEnabled(ui->checkBox_hwmon_temp_abort, {ui->spinBox_hwmon_temp_abort});

    // attackIndexChanged() refreshes the preview through
    // updateViewAttackMode(); connecting it to commandChanged() as well would
    // rebuild the preview twice for every mode change.
    connect(ui->comboBox_attack, &QComboBox::currentIndexChanged, this,
            &MainWindow::attackIndexChanged);
}

// One checkbox enables its targets while it is checked; the state is applied
// at bind time, so the .ui defaults and the connections cannot drift apart.
void MainWindow::bindEnabled(QAbstractButton *toggle, const QList<QWidget *> &targets)
{
    connect(toggle, &QAbstractButton::toggled, this, [targets](bool checked) {
        for (QWidget *target : targets) {
            target->setEnabled(checked);
        }
    });
    for (QWidget *target : targets) {
        target->setEnabled(toggle->isChecked());
    }
}

// The inverted pair: the target is enabled while the checkbox is NOT checked.
void MainWindow::bindDisabled(QAbstractButton *toggle, const QList<QWidget *> &targets)
{
    connect(toggle, &QAbstractButton::toggled, this, [targets](bool checked) {
        for (QWidget *target : targets) {
            target->setEnabled(!checked);
        }
    });
    for (QWidget *target : targets) {
        target->setEnabled(!toggle->isChecked());
    }
}

MainWindow::~MainWindow()
{
    m_wordlistActions.reset();
    m_pcfgActions.reset();
    m_tableActions.reset();
    m_feedActions.reset();
    m_wordlistList.reset();
    m_pcfgRulesetList.reset();
    m_tableList.reset();
    m_feedArgumentList.reset();
    m_sessionController.reset();
    m_hashTypeController = nullptr;
    m_commandController.reset();
    m_maskController.reset();
    // ~QWidget emits editingFinished after delete ui; disconnect first.
    disconnect(ui->comboBox_hash_type->lineEdit(), &QLineEdit::editingFinished, this,
               &MainWindow::hashTypeEditingFinished);
    delete ui;
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);

    // Fit once, on the first show. Guarded because hiding and restoring the
    // window must not override a size the user has chosen in the meantime.
    if (!m_sizedToContent) {
        m_sizedToContent = true;
        fitToContent();
    }
}

// Size the window for every tab: the tallest sets the height, the widest the
// width, and the attack tab is measured across all modes so switching modes
// cannot introduce a scrollbar.
void MainWindow::fitToContent()
{
    QWidget *currentTab = ui->tabWidget_main->currentWidget();
    if (!currentTab) {
        return;
    }
    QScrollArea *currentArea = currentTab->findChild<QScrollArea *>();
    if (!currentArea || !currentArea->widget()) {
        return;
    }

    // The scroll area's own sizeHint is capped and does not describe the tab
    // content. Derive the window chrome from the geometry it has on first
    // show: the difference between the window and the scroll area that fills
    // it holds the menu bar, margins, tab bar and frame, and is the same for
    // every tab.
    const QSize chrome = size() - currentArea->size();

    // A screen too small for the content keeps the window on-screen; the
    // scroll areas stay in place and show their scrollbars as the fallback.
    // The margin leaves room for the window decorations.
    const QScreen *scr = screen();
    QSize cap;
    if (scr) {
        cap = scr->availableGeometry().size()
              - QSize(AppConstants::Presentation::ScreenMarginWidth,
                      AppConstants::Presentation::ScreenMarginHeight);
    }

    // Hidden pages report the minima they had before their layouts first ran.
    // Resolve every page first, then take the largest minimum in each
    // direction independently: one tab can be the height reference while
    // another is the width reference.
    struct TabMinimum {
        QScrollArea *area;
        QSize minimum;
    };

    // The width decides how far the mode hint rewraps, its wrapped height
    // whether a scrollbar is needed; iterate until the width settles.
    QSize target;
    int contentWidth = 0;
    for (int pass = 0; pass < 3; ++pass) {
        // The attack tab's own minimum describes the selected mode alone.
        const QSize attackEnvelope = attackModeEnvelope(contentWidth);

        QList<TabMinimum> tabMinima;
        QSize contentMinimum(0, 0);
        for (int i = 0; i < ui->tabWidget_main->count(); ++i) {
            QWidget *tab = ui->tabWidget_main->widget(i);
            if (!tab) {
                continue;
            }
            QScrollArea *area = tab->findChild<QScrollArea *>();
            if (!area || !area->widget()) {
                continue;
            }
            activateLayouts(area->widget());
            QSize minimum = area->widget()->minimumSizeHint();
            if (contentWidth > 0) {
                // Wrapping labels report one line; ask for the real height.
                const int wrapped = area->widget()->heightForWidth(contentWidth);
                if (wrapped > minimum.height()) {
                    minimum.setHeight(wrapped);
                }
            }
            if (area == ui->scrollArea_attack && !attackEnvelope.isEmpty()) {
                minimum = attackEnvelope;
            }
            tabMinima.append({area, minimum});
            contentMinimum = contentMinimum.expandedTo(minimum);
        }
        if (tabMinima.isEmpty()) {
            return;
        }

        target = chrome + contentMinimum;
        if (scr) {
            target = target.boundedTo(cap);
        }

        // A tab taller than the final viewport shows a vertical scrollbar.
        // Reserve its width so that content does not need a horizontal
        // scrollbar as well.
        const int viewportHeight = target.height() - chrome.height();
        int requiredWidth = 0;
        for (const TabMinimum &tab : std::as_const(tabMinima)) {
            int width = tab.minimum.width();
            if (tab.minimum.height() > viewportHeight) {
                width += tab.area->verticalScrollBar()->sizeHint().width();
            }
            requiredWidth = qMax(requiredWidth, width);
        }
        if (requiredWidth == contentWidth) {
            break;
        }
        contentWidth = requiredWidth;
    }

    target.setWidth(chrome.width() + contentWidth);
    if (scr) {
        target.setWidth(qMin(target.width(), cap.width()));
    }

    resize(target);
}

// The largest minimum over every mode, because the tab reports only the
// selected one's. wrapWidth is the content width the mode hint wraps at; zero
// means the caller has no width yet and no wrapping correction is applied.
QSize MainWindow::attackModeEnvelope(int wrapWidth)
{
    QWidget *content = ui->scrollArea_attack->widget();
    if (!content) {
        return {};
    }
    // The combo is filled in the constructor; keep a defensive fallback for a
    // window whose modes are not set up yet.
    if (ui->comboBox_attack->count() == 0) {
        return content->minimumSizeHint();
    }

    const AttackMode current = currentAttackMode();
    const bool updates = content->updatesEnabled();
    content->setUpdatesEnabled(false);

    QSize envelope(0, 0);
    for (int i = 0; i < ui->comboBox_attack->count(); ++i) {
        const auto mode = static_cast<AttackMode>(ui->comboBox_attack->itemData(i).toInt());
        m_attackModeView.apply(mode);
        activateLayouts(content);
        QSize minimum = content->minimumSizeHint();
        if (wrapWidth > 0) {
            const int wrapped = content->heightForWidth(wrapWidth);
            if (wrapped > minimum.height()) {
                minimum.setHeight(wrapped);
            }
        }
        // A hidden advisory still reserves its row for a mask mode; a
        // visible one was measured above.
        if (CommandBuilder::attackUsesMask(mode) && ui->label_mask_feedback->isHidden()) {
            minimum.setHeight(minimum.height() + ui->label_mask_feedback->minimumSize().height()
                              + ui->horizontalLayout_mask_feedback->spacing());
        }
        envelope = envelope.expandedTo(minimum);
    }

    // Leave the tab showing the mode the user (or a restored session) chose.
    m_attackModeView.apply(current);
    activateLayouts(content);
    content->setUpdatesEnabled(updates);

    return envelope;
}

/*************** Menu Bar ***************/

void MainWindow::exportTriggered()
{
    const QString file = QFileDialog::getSaveFileName(
        this, tr("Export session"), suggestedExportPath(AppConstants::Files::SessionExport),
        tr("JSON Files (*.json)"));

    if (file.isEmpty()) {
        return;
    }

    QString error;
    const QJsonObject values = m_sessionController->values();
    if (StateFile::write(file, AppConstants::FileSections::Session, AppConstants::Sessions::Version,
                         values, &error)) {
        showPlainMessage(this, QMessageBox::Information, tr("Exported"),
                         tr("Session exported to “%1”.").arg(file));
    } else {
        showPlainMessage(this, QMessageBox::Warning, tr("Export failed"), error);
    }
}

void MainWindow::importTriggered()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Import session"), suggestedFolder(),
                                                      tr("JSON Files (*.json)"));

    if (file.isEmpty()) {
        return;
    }

    const StateFile::Document document = StateFile::readDocument(
        file, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
    if (document.status == StateFile::Status::Unreadable) {
        showPlainMessage(this, QMessageBox::Warning, tr("Import failed"), document.error);
        return;
    }

    if (document.status == StateFile::Status::Newer) {
        showPlainMessage(
            this, QMessageBox::Warning, tr("Import failed"),
            StateFile::newerVersionNote(document.version, AppConstants::Sessions::Version));
        return;
    }

    // The mapping applies the values; the hash type is the one it cannot
    // take yet, see HashTypeController::restoreFromSession().
    const QStringList notes = m_sessionController->applyDocument(document);

    if (notes.isEmpty()) {
        showPlainMessage(this, QMessageBox::Information, tr("Imported"),
                         tr("Session imported from “%1”.").arg(file));
    } else {
        showPlainMessage(
            this, QMessageBox::Warning, tr("Imported"),
            tr("Session imported from “%1”.\n\n%2").arg(file, notes.join(QLatin1Char('\n'))));
    }
}

void MainWindow::exportSettingsTriggered()
{
    const QString file = QFileDialog::getSaveFileName(
        this, tr("Export settings"), suggestedExportPath(AppConstants::Files::SettingsExport),
        tr("JSON Files (*.json)"));

    if (file.isEmpty()) {
        return;
    }

    QString error;
    if (StateFile::write(file, AppConstants::FileSections::Settings,
                         AppConstants::Settings::Version, SettingsDialog::savedSettings(),
                         &error)) {
        showPlainMessage(this, QMessageBox::Information, tr("Exported"),
                         tr("Settings exported to “%1”.").arg(file));
    } else {
        showPlainMessage(this, QMessageBox::Warning, tr("Export failed"), error);
    }
}

void MainWindow::importSettingsTriggered()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Import settings"),
                                                      suggestedFolder(), tr("JSON Files (*.json)"));

    if (file.isEmpty()) {
        return;
    }

    const StateFile::Document document = StateFile::readDocument(
        file, AppConstants::FileSections::Settings, AppConstants::Settings::Version);
    if (document.status == StateFile::Status::Unreadable) {
        showPlainMessage(this, QMessageBox::Warning, tr("Import failed"), document.error);
        return;
    }

    if (document.status == StateFile::Status::Newer) {
        showPlainMessage(
            this, QMessageBox::Warning, tr("Import failed"),
            StateFile::newerVersionNote(document.version, AppConstants::Settings::Version));
        return;
    }

    // The dialog opens with the values of the file in it, so the user reviews
    // them before Save applies them.
    SettingsDialog settingsDialog(this);
    QStringList notes = settingsDialog.applyImportedSettings(document.values);
    notes << StateFile::versionNotes(document.version, AppConstants::Settings::Version,
                                     document.otherSections);

    QStringList message;
    message << tr("Settings loaded from “%1”.").arg(file);
    message << tr("Review them and save to apply them.");
    message << notes;

    if (notes.isEmpty()) {
        showPlainMessage(this, QMessageBox::Information, tr("Imported"),
                         message.join(QLatin1Char('\n')));
    } else {
        showPlainMessage(this, QMessageBox::Warning, tr("Imported"),
                         message.join(QLatin1Char('\n')));
    }

    if (settingsDialog.exec() == QDialog::Accepted) {
        // An import can change the binary name and the short/long parameter
        // choice too, so it gets the same refresh as a save from the menu.
        refreshAfterSettingsChange();
    }
}

// Tools → Load Example Session → <attack mode>
void MainWindow::loadExampleSession(AttackMode mode)
{
    const Examples::Entry *entry = ExampleSession::find(mode);
    if (!entry) {
        return;
    }

    // Loading replaces the form, so confirm first.
    const auto answer = QMessageBox::question(
        this, tr("Load example session"),
        tr("Load the %1 example? The current session is lost.\n\n"
           "The example cracks a test hash; hashcat should recover the password %2.")
            .arg(AttackModeView::name(mode), QString(entry->password)),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    // The examples are compiled into this build, so their format version
    // cannot be newer than this one; the test keeps the resources current.
    StateFile::Document document =
        StateFile::readDocument(QString(entry->resource), AppConstants::FileSections::Session,
                                AppConstants::Sessions::Version);
    if (document.status == StateFile::Status::Unreadable) {
        showPlainMessage(this, QMessageBox::Warning, tr("Load example session"), document.error);
        return;
    }

    // The wordlists, rules and tables of an example are resources too, and
    // hashcat can only read real files: unpack them first, then point the
    // session at that directory.
    QString error;
    if (ExampleSession::containsExamplePrefix(document.values)) {
        QString directory;
        if (!ExampleSession::materialize(&directory, &error)) {
            showPlainMessage(this, QMessageBox::Warning, tr("Load example session"), error);
            return;
        }
        document.values = ExampleSession::withExamplePaths(document.values, directory).toObject();
    }

    const QStringList notes = m_sessionController->applyDocument(document);
    if (!notes.isEmpty()) {
        showPlainMessage(this, QMessageBox::Warning, tr("Load example session"),
                         notes.join(QLatin1Char('\n')));
    }
}

// Tools → Reset Session
void MainWindow::resetSessionTriggered()
{
    const auto answer =
        QMessageBox::question(this, tr("Reset session"),
                              tr("Reset every field to its default? The current session is lost."),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    if (!m_sessionController->resetToDefaults()) {
        return;
    }
    // The recipe row and the mode's fields follow the restored defaults.
    updateHashTypeDependencies();
    m_attackModeView.apply(currentAttackMode());
    updateRemoveKeepGuessing();
}

void MainWindow::settingsTriggered()
{
    SettingsDialog settingsDialog(this);
    if (settingsDialog.exec() == QDialog::Accepted) {
        refreshAfterSettingsChange();
    }
}

void MainWindow::quitTriggered()
{
    qApp->quit();
}

void MainWindow::aboutQtTriggered()
{
    QApplication::aboutQt();
}

void MainWindow::aboutTriggered()
{
    AboutDialog about(this);
    about.exec();
}

void MainWindow::keyboardShortcutsTriggered()
{
    ShortcutsDialog dialog(combinedShortcuts(*this), this);
    dialog.exec();
}

void MainWindow::identifyHashTriggered()
{
    m_hashTypeController->commitEditor();
    // Stack-local like AboutDialog: persistent widgets enter session serialization.
    IdentifyDialog dialog(this);
    dialog.setInput(ui->lineEdit_hashfile->text());
    const QVariant hashType = ui->comboBox_hash_type->currentData();
    dialog.setParseOptions(
        {hashType.isValid() ? hashType.toInt() : AppConstants::Hashcat::AutoDetectHashType,
         ui->lineEdit_hash_recipe->text(), ui->checkBox_hex_salt->isChecked(),
         ui->checkBox_ignoreusername->isChecked()});
    dialog.setApplyHandler([this](int hashTypeId, const std::optional<QString> &input) {
        return applyIdentifiedHashType(hashTypeId, input);
    });
    dialog.exec();
}

void MainWindow::backendInfoTriggered()
{
    BackendInfoDialog dialog(this);
    dialog.exec();
}

bool MainWindow::preparePotfileQuery(const QString &title, PotfileQueryInput &input,
                                     QString &modeName, QString &hashcatPath)
{
    refreshHashcatEnvironment();
    const QString entered = ui->lineEdit_hashfile->text().trimmed();
    if (entered.isEmpty()) {
        showPlainMessage(this, QMessageBox::Information, title,
                         tr("Enter a hash or select a hash file first."));
        return false;
    }

    const QString configured = m_hashcatEnvironment.configuredPath();
    if (configured.isEmpty()) {
        showPlainMessage(this, QMessageBox::Information, title,
                         tr("No hashcat executable is configured. Set one in Settings."));
        return false;
    }
    hashcatPath = m_hashcatEnvironment.resolvedPath();
    if (hashcatPath.isEmpty()) {
        showPlainMessage(this, QMessageBox::Warning, title,
                         tr("The configured hashcat executable is not found:\n%1").arg(configured));
        return false;
    }

    const QVariant hashTypeData = ui->comboBox_hash_type->currentData();
    input.parse.hashType =
        hashTypeData.isValid() ? hashTypeData.toInt() : AppConstants::Hashcat::AutoDetectHashType;
    // Auto-detect is best-effort: a wrong mode silently miscounts the potfile.
    if (input.parse.hashType < 0) {
        showPlainMessage(this, QMessageBox::Information, title,
                         PotfileCheck::missingHashTypeMessage());
        ui->comboBox_hash_type->setFocus();
        return false;
    }
    input.parse.hashRecipe = ui->lineEdit_hash_recipe->text();
    input.parse.hexSalt = ui->checkBox_hex_salt->isChecked();
    // The recipe is part of mode 4000; without it hashcat refuses even --show.
    if (input.parse.hashType == AppConstants::Hashcat::RecipeHashType
        && input.parse.hashRecipe.trimmed().isEmpty()) {
        LaunchValidator::LaunchProblem problem;
        problem.code = LaunchValidator::LaunchError::NoHashRecipe;
        showLaunchError(problem, LaunchValidator::LaunchContext{});
        return false;
    }
    input.hashInput = PotfileQuery::resolveHashInput(entered, hashcatPath);
    // Resolve against the directory hashcat runs in, so the query reads the
    // same potfile a launch would.
    input.potfilePath = PotfileQuery::resolvePath(ui->lineEdit_potfile_path->text(), hashcatPath);
    input.parse.username = ui->checkBox_ignoreusername->isChecked();
    // The editor may hold a name that was never selected; the results title
    // must name the mode the query uses.
    const int typeIndex = ui->comboBox_hash_type->currentIndex();
    modeName = typeIndex >= 0 ? ui->comboBox_hash_type->itemText(typeIndex) : QString();
    return true;
}

void MainWindow::potfileInspectorTriggered()
{
    PotfileInspectorDialog dialog(this);
    dialog.setPotfilePath(ui->lineEdit_potfile_path->text());
    dialog.exec();
}

void MainWindow::potfileCheckTriggered()
{
    if (refuseWhileHashTypesLoad(tr("Check against potfile"))) {
        return;
    }
    m_hashTypeController->commitEditor();
    PotfileQueryInput input;
    QString modeName;
    QString hashcatPath;
    if (!preparePotfileQuery(tr("Check against potfile"), input, modeName, hashcatPath)) {
        return;
    }

    ui->actionPotfileCheck->setEnabled(false);

    std::optional<PotfileCheckResult> result;
    QProgressDialog progress(tr("Checking potfile…"), tr("Cancel"), 0, 0, this);
    progress.setWindowTitle(tr("Check against potfile"));
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setAutoClose(false);
    progress.setAutoReset(false);

    const QMetaObject::Connection finishedConnection =
        connect(m_potfileCheck.get(), &PotfileCheck::finished, &progress,
                [&result, &progress](const PotfileCheckResult &checkResult) {
                    result = checkResult;
                    progress.accept();
                });
    auto canceled = std::make_shared<bool>(false);
    const auto markCanceled = [canceled] { *canceled = true; };
    connect(&progress, &QProgressDialog::canceled, m_potfileCheck.get(), &PotfileCheck::cancel);
    connect(&progress, &QDialog::rejected, m_potfileCheck.get(), &PotfileCheck::cancel);
    connect(&progress, &QProgressDialog::canceled, &progress, markCanceled);
    connect(&progress, &QDialog::rejected, &progress, markCanceled);

    // Start after exec() has entered its event loop: a reply fast enough to
    // finish first would otherwise close the dialog before it is shown. A
    // dialog canceled before this fires must not start a query at all.
    QTimer::singleShot(0, m_potfileCheck.get(), [this, hashcatPath, input, canceled] {
        if (*canceled) {
            return;
        }
        m_potfileCheck->start(hashcatPath, input);
    });

    progress.exec();
    disconnect(finishedConnection);
    ui->actionPotfileCheck->setEnabled(true);

    if (!result) {
        // The dialog was closed while the query was still running.
        m_potfileCheck->cancel();
        showPlainMessage(this, QMessageBox::Information, tr("Check against potfile"),
                         tr("Check canceled."));
        return;
    }

    switch (result->status) {
    case PotfileCheckResult::Status::Ok:
    case PotfileCheckResult::Status::LeftUnknown: {
        PotfileResultsDialog dialog(this);
        dialog.setResult(*result, modeName, input.potfilePath);
        dialog.exec();
        break;
    }
    case PotfileCheckResult::Status::Canceled:
        showPlainMessage(this, QMessageBox::Information, tr("Check against potfile"),
                         tr("Check canceled."));
        break;
    case PotfileCheckResult::Status::ShowFailed: {
        // The combined output can be long: keep it expandable and copyable.
        const QString summary = result->diagnostic.section(QLatin1Char('\n'), 0, 0).trimmed();
        QMessageBox box(QMessageBox::Warning, tr("Check against potfile"),
                        summary.isEmpty() ? tr("hashcat could not query the potfile.") : summary,
                        QMessageBox::Ok, this);
        box.setTextFormat(Qt::PlainText);
        if (result->diagnostic != summary) {
            box.setDetailedText(result->diagnostic);
        }
        box.exec();
        break;
    }
    }
}

bool MainWindow::applyIdentifiedHashType(int hashTypeId, const std::optional<QString> &input)
{
    // An empty or in-flight list is not the final word from this binary: a
    // reload still shows the previous list, so don't call the id unsupported.
    if (m_hashTypeController->isLoading()
        || (!m_hashTypeController->hasLoadedPath() && ui->comboBox_hash_type->count() <= 1)) {
        QMessageBox::information(this, tr("Identify hash"),
                                 tr("The hash type list is unavailable or still loading. Nothing "
                                    "was changed. Check the hashcat path in Settings or try again "
                                    "once the list is available."));
        return false;
    }

    const int index = ui->comboBox_hash_type->findData(hashTypeId);
    if (index < 0) {
        QMessageBox::warning(this, tr("Identify hash"),
                             tr("Hash mode %1 is not in this hashcat’s hash-type list. "
                                "Nothing was changed.")
                                 .arg(hashTypeId));
        return false;
    }
    ui->comboBox_hash_type->setCurrentIndex(index);
    // An unchanged input keeps the form's own text; an edited one is written
    // back raw, never as a resolved absolute path.
    if (input.has_value()) {
        ui->lineEdit_hashfile->setText(input.value());
    }
    return true;
}

// Restores the session once, before show(): the window must not paint the
// default state first, and the first fit has to measure the restored content.
void MainWindow::restoreSession()
{
    m_sessionController->restore();
}

void MainWindow::offerSessionFileRecovery(const QString &file, const QString &message)
{
    QMessageBox box(QMessageBox::Warning, tr("Session warning"), message, QMessageBox::NoButton,
                    this);
    box.setTextFormat(Qt::PlainText);
    box.setInformativeText(
        tr("Move the file aside to start with a fresh session? It is renamed, never deleted."));
    QPushButton *move = box.addButton(tr("Move file aside"), QMessageBox::ActionRole);
    QPushButton *keep = box.addButton(tr("Keep file"), QMessageBox::RejectRole);
    box.setDefaultButton(keep);
    box.setEscapeButton(keep);
    box.exec();
    if (box.clickedButton() != move) {
        return;
    }

    // Bump the suffix until the backup name is free.
    const QString backup = uniqueBackupPath(file);
    if (!QFile::rename(file, backup)) {
        QMessageBox warning(QMessageBox::Warning, tr("Session warning"),
                            tr("The session file could not be moved to:\n%1").arg(backup),
                            QMessageBox::Ok, this);
        warning.setTextFormat(Qt::PlainText);
        warning.exec();
        return;
    }
    QMessageBox moved(QMessageBox::Information, tr("Session warning"),
                      tr("The session file was moved to:\n%1").arg(backup), QMessageBox::Ok, this);
    moved.setTextFormat(Qt::PlainText);
    moved.exec();
}

// A blocked save keeps the run in a sibling file. Offer it once the stored
// file has had its say. Any answer that leaves the run unused renames it
// aside: the save slot must not overwrite it.
void MainWindow::offerRecoveredSession(const QString &file)
{
    QMessageBox box(
        QMessageBox::Question, tr("Session recovery"),
        tr("A session from an earlier run could not be saved in the usual place:\n%1").arg(file),
        QMessageBox::NoButton, this);
    box.setTextFormat(Qt::PlainText);
    box.setInformativeText(tr("Restore it? If not, the file is kept as a backup."));
    QPushButton *restore = box.addButton(tr("Restore"), QMessageBox::ActionRole);
    QPushButton *keep = box.addButton(tr("Keep file"), QMessageBox::RejectRole);
    box.setDefaultButton(keep);
    box.setEscapeButton(keep);
    box.exec();
    if (box.clickedButton() != restore) {
        moveRecoveredSessionAside(file);
        return;
    }

    const StateFile::Document document = StateFile::readDocument(
        file, AppConstants::FileSections::Session, AppConstants::Sessions::Version);
    if (document.status != StateFile::Status::Read) {
        const QString problem =
            document.status == StateFile::Status::Newer
                ? tr("The recovered session was written by a newer version.")
                : tr("The recovered session could not be read:\n%1").arg(document.error);
        QMessageBox warning(QMessageBox::Warning, tr("Session recovery"), problem, QMessageBox::Ok,
                            this);
        warning.setTextFormat(Qt::PlainText);
        warning.exec();
        // The file stays unusable for this build; keep it out of the slot.
        moveRecoveredSessionAside(file);
        return;
    }

    const QStringList notes = m_sessionController->applyDocument(document);
    if (!notes.isEmpty()) {
        QMessageBox warning(QMessageBox::Warning, tr("Session recovery"),
                            notes.join(QLatin1Char('\n')), QMessageBox::Ok, this);
        warning.setTextFormat(Qt::PlainText);
        warning.exec();
    }
}

// The recovered run is renamed, never deleted, and the save slot is free
// afterwards.
void MainWindow::moveRecoveredSessionAside(const QString &file)
{
    const QString backup = uniqueBackupPath(file);
    if (QFile::rename(file, backup)) {
        return;
    }
    QMessageBox warning(QMessageBox::Warning, tr("Session recovery"),
                        tr("The recovered session could not be moved to:\n%1").arg(backup),
                        QMessageBox::Ok, this);
    warning.setTextFormat(Qt::PlainText);
    warning.exec();
}

// The recipe belongs to hash mode 4000 alone, so its row only exists where
// hashcat reads it. The value itself is left in the field: the builder drops
// a stale recipe for any other type, so switching away and back keeps it.
void MainWindow::updateHashTypeDependencies()
{
    const bool recipe =
        ui->comboBox_hash_type->currentData().toInt() == AppConstants::Hashcat::RecipeHashType;
    ui->label_hash_recipe->setVisible(recipe);
    ui->lineEdit_hash_recipe->setVisible(recipe);
}

void MainWindow::hashTypeEditingFinished()
{
    m_hashTypeController->editingFinished();
}

void MainWindow::initExampleSessionMenu()
{
    for (const Examples::Entry &entry : Examples::All) {
        QAction *action =
            ui->menuLoadExampleSession->addAction(AttackModeView::name(entry.attackMode));
        action->setData(static_cast<int>(entry.attackMode));
        connect(action, &QAction::triggered, this,
                [this, mode = entry.attackMode] { loadExampleSession(mode); });
    }
}

// Fills the attack combo once, in the constructor. The numeric id travels
// as item data: the displayed text is what a translation changes, the id is
// what has to end up on the command line. A settings change must not refill
// it: that would silently reset the selected mode to Straight.
void MainWindow::initAttackModes()
{
    for (const AttackMode mode : AllAttackModes) {
        ui->comboBox_attack->addItem(AttackModeView::name(mode), static_cast<int>(mode));
    }
}

// The refresh after the settings were saved or imported: re-run the query
// when the binary changed - or when nothing was ever loaded and the path may
// be usable now - and rebuild the preview, which carries the binary name and
// the short/long parameter choice. The comparison uses the resolved program,
// the one the loader records.
void MainWindow::refreshHashcatEnvironment()
{
    m_hashcatEnvironment.reloadFromSettings();
    m_commandController->setEnvironment(m_hashcatEnvironment);
}

void MainWindow::refreshAfterSettingsChange()
{
    refreshHashcatEnvironment();
    if (m_hashTypeController->shouldReload()) {
        m_hashTypeController->reload(fileMenuLabel(), settingsMenuLabel());
    }
    // Relative wordlists, rulesets, tables and the cache path follow the
    // program directory, so a new binary changes what they point at.
    updatePathMonitorBasePaths();
    // A new hashcat path changes what relative mask and charset paths
    // resolve to.
    m_maskController->refresh();
    commandChanged();
}

void MainWindow::attackIndexChanged([[maybe_unused]] int index)
{
    updateViewAttackMode();
}

void MainWindow::updateViewAttackMode()
{
    m_attackModeView.apply(currentAttackMode());
    updateRemoveKeepGuessing();
    commandChanged();
}

void MainWindow::updateRemoveKeepGuessing()
{
    const bool association = currentAttackMode() == AttackMode::Association;
    const bool remove = ui->checkBox_remove->isChecked();
    const bool keep = ui->checkBox_keep_guessing->isChecked();
    const bool both = remove && keep;
    ui->checkBox_remove->setEnabled((!association || remove) && (!keep || both));
    ui->checkBox_keep_guessing->setEnabled(!remove || both);
    if (!association) {
        ui->checkBox_remove->setToolTip(m_removeToolTip);
    } else if (remove) {
        ui->checkBox_remove->setToolTip(
            tr("Not available in Association mode. Uncheck to launch."));
    } else {
        ui->checkBox_remove->setToolTip(tr("Not available in Association mode."));
    }
}

AttackMode MainWindow::currentAttackMode() const
{
    return static_cast<AttackMode>(ui->comboBox_attack->currentData().toInt());
}

void MainWindow::openHashFileClicked()
{
    QString hashfile = QFileDialog::getOpenFileName(this, tr("Open hash file"));
    if (!hashfile.isEmpty()) {
        ui->lineEdit_hashfile->setText(QDir::toNativeSeparators(hashfile));
    }
}

void MainWindow::openOutfileClicked()
{
    QString outfile = QFileDialog::getSaveFileName(this, tr("Save output file"));
    if (!outfile.isEmpty()) {
        ui->lineEdit_outfile->setText(QDir::toNativeSeparators(outfile));
    }
}

void MainWindow::openPotfilePathClicked()
{
    // The potfile may not exist yet, so offer a new name too.
    const QString path = QFileDialog::getSaveFileName(this, tr("Choose potfile"));
    if (!path.isEmpty()) {
        ui->lineEdit_potfile_path->setText(QDir::toNativeSeparators(path));
    }
}

void MainWindow::openCachePathClicked()
{
    // hashcat only accepts an existing directory here, so the dialog offers
    // no file name to invent.
    const QString path = QFileDialog::getExistingDirectory(this, tr("Open cache directory"));
    if (!path.isEmpty()) {
        ui->lineEdit_cache_path->setText(QDir::toNativeSeparators(path));
    }
}

void MainWindow::addFeedClicked()
{
    // Only a file path goes through the dialog: the bundled feeds (random,
    // wordlist, …) are names the user types.
    const QString file = QFileDialog::getOpenFileName(this, tr("Open feed file"));
    if (!file.isEmpty()) {
        ui->lineEdit_feed->setText(QDir::toNativeSeparators(file));
    }
}

// The one owner of the rules choice's enable state: the radio pair decides
// which side applies at all, each file box whether its field is live. Every
// widget feeding the predicate is connected here, so a session that checks a
// file box under the generated side cannot enable its field.
void MainWindow::updateRulesDependencies()
{
    const bool useFiles = ui->radioButton_use_rules_file->isChecked();
    ui->checkBox_rulesfile_1->setEnabled(useFiles);
    ui->checkBox_rulesfile_2->setEnabled(useFiles);
    ui->checkBox_rulesfile_3->setEnabled(useFiles);
    // The join flag is only meaningful next to the files it joins; the
    // generated-rules radio is the other half of the same choice.
    ui->checkBox_rules_concat->setEnabled(useFiles);

    const auto applySide = [useFiles](QCheckBox *box, QLineEdit *field, QPushButton *button) {
        const bool enabled = useFiles && box->isChecked();
        field->setEnabled(enabled);
        button->setEnabled(enabled);
    };
    applySide(ui->checkBox_rulesfile_1, ui->lineEdit_rulesfile_1, ui->pushButton_open_rulesfile_1);
    applySide(ui->checkBox_rulesfile_2, ui->lineEdit_rulesfile_2, ui->pushButton_open_rulesfile_2);
    applySide(ui->checkBox_rulesfile_3, ui->lineEdit_rulesfile_3, ui->pushButton_open_rulesfile_3);
}

void MainWindow::openRulesFile1Clicked()
{
    QString rulesfile = QFileDialog::getOpenFileName(this, tr("Open rules file"));
    if (!rulesfile.isEmpty()) {
        ui->lineEdit_rulesfile_1->setText(QDir::toNativeSeparators(rulesfile));
    }
}

void MainWindow::openRulesFile2Clicked()
{
    QString rulesfile = QFileDialog::getOpenFileName(this, tr("Open rules file"));
    if (!rulesfile.isEmpty()) {
        ui->lineEdit_rulesfile_2->setText(QDir::toNativeSeparators(rulesfile));
    }
}

void MainWindow::openRulesFile3Clicked()
{
    QString rulesfile = QFileDialog::getOpenFileName(this, tr("Open rules file"));
    if (!rulesfile.isEmpty()) {
        ui->lineEdit_rulesfile_3->setText(QDir::toNativeSeparators(rulesfile));
    }
}

void MainWindow::hashFileTextChanged(const QString &text)
{
    if (m_suppressOutfileSuggestion) {
        return;
    }

    // Suggest "<hash file>.out" only for an existing file; the suggestion
    // follows the hash name until the user takes the field over.
    const HashInput input = HashInput::resolve(text, m_hashcatEnvironment.resolvedPath());
    const QString suggestion = input.kind == HashInput::Kind::File
                                   ? input.text + AppConstants::Defaults::OutfileSuffix
                                   : QString();
    QLineEdit *outfile = ui->lineEdit_outfile;
    if (outfile->text().isEmpty() || outfile->text() == m_suggestedOutfile) {
        m_suggestedOutfile = suggestion;
        outfile->setText(suggestion);
    }
}

void MainWindow::copyCommandToClipboard()
{
    if (refuseWhileHashTypesLoad(tr("Copy command"))) {
        return;
    }
    // A typed mode counts before the preview is built.
    m_hashTypeController->commitEditor();
    // A pending text edit must not leave the clipboard with the previous command.
    const QString text = m_commandController->previewText();
    // QApplication::clipboard() is null on platforms without clipboard support
    QClipboard *clipboard = QApplication::clipboard();
    if (clipboard) {
        clipboard->setText(text);
        QToolTip::showText(QCursor::pos(), tr("Copied to the clipboard"),
                           ui->pushButton_copy_clipboard, {}, 2000);
    }
}

// The copy and the launch share one script builder, so what this puts on the
// clipboard is exactly what a PowerShell terminal would run, only readable.
void MainWindow::copyPowerShellScript()
{
    if (refuseWhileHashTypesLoad(tr("Copy as PowerShell script"))) {
        return;
    }
    refreshHashcatEnvironment();
    m_hashTypeController->commitEditor();
    const QString hashcatPath = m_hashcatEnvironment.configuredPath();
    const QString resolved = m_hashcatEnvironment.resolvedPath();

    if (resolved.isEmpty()) {
        // The path is user supplied, so the message is plain text: a '<' in
        // it would be read as markup by the default AutoText.
        QMessageBox box(
            QMessageBox::Information, tr("Copy as PowerShell script"),
            hashcatPath.isEmpty()
                ? tr("Select the hashcat executable under %1 → %2 first.")
                      .arg(fileMenuLabel(), settingsMenuLabel())
                : tr("The configured hashcat executable is not found:\n%1").arg(hashcatPath),
            QMessageBox::Ok, this);
        box.setTextFormat(Qt::PlainText);
        box.exec();
        return;
    }

    const QString script = TerminalCatalog::powerShellScript(
        resolved, CommandBuilder::build(m_commandController->collectOptions()),
        showLaunchCommand());
    if (QClipboard *clipboard = QApplication::clipboard()) {
        clipboard->setText(script);
        QToolTip::showText(QCursor::pos(), tr("PowerShell script copied to the clipboard"), this,
                           {}, 2000);
    }
}

void MainWindow::startClicked()
{
    if (refuseWhileHashTypesLoad(tr("Start"))) {
        return;
    }
    refreshHashcatEnvironment();
    // A typed mode is a selection even when the field never lost focus.
    m_hashTypeController->commitEditor();
    // Everything the validation reads is collected here, on the GUI thread;
    // the validator itself looks at no settings. The option checks run first:
    // they are what the user has just configured, and hashcat would only
    // answer them with a usage error after the run has started.
    LaunchValidator::LaunchContext context;
    context.options = m_commandController->collectOptions();

    auto &settings = SettingsManager::instance();
    context.hashcatPath = m_hashcatEnvironment.configuredPath();
    context.resolvedHashcatPath = m_hashcatEnvironment.resolvedPath();
    context.configuredTerminal = settings.getKey<QString>(AppConstants::SettingsKeys::Terminal);
    const QMap<QString, QString> terminals = TerminalCatalog::availableTerminals();
    context.availableTerminals = terminals.keys();

    // Nothing is started unless the configuration is known to be complete.
    const LaunchValidator::LaunchProblem problem = LaunchValidator::validate(context);
    if (problem) {
        showLaunchError(problem, context);
        return;
    }

    // The terminal command line is built in one place: PowerShell gets an
    // encoded script, so no hash, mask, path or session value is parsed as
    // shell code. The terminal stays open after hashcat exits, as before.
    // Every program is the resolved absolute one, never the stored text.
    const LaunchCommand command = TerminalCatalog::launchCommand(
        context.configuredTerminal, terminals.value(context.configuredTerminal),
        context.resolvedHashcatPath, CommandBuilder::build(context.options), true,
        showLaunchCommand());
    if (command.refusal != LaunchCommand::Refusal::None) {
        showLaunchMessage(messageFor(command, context.configuredTerminal));
        return;
    }

    QString launchError;
    if (!TerminalCatalog::launchDetached(command, context.resolvedHashcatPath, &launchError)) {
        showPlainMessage(
            this, QMessageBox::Warning, tr("Launch failed"),
            tr("Could not start “%1”: %2").arg(context.configuredTerminal, launchError));
    }
}

void MainWindow::showLaunchError(const LaunchValidator::LaunchProblem &problem,
                                 const LaunchValidator::LaunchContext &context)
{
    // The menu labels are computed here: the presenter must not know the menu widgets.
    const LaunchMessage message =
        messageFor(problem, context, fileMenuLabel(), settingsMenuLabel());
    if (message.text.isEmpty()) {
        return;
    }
    showLaunchMessage(message);
    focusProblemField(problem);
}

void MainWindow::focusProblemField(const LaunchValidator::LaunchProblem &problem)
{
    using Error = LaunchValidator::LaunchError;

    QWidget *field = nullptr;

    // The widget a path role lives in. A collision detail names both paths
    // ("one\ntwo"), so a field matches when its text is either spelling.
    const auto fieldForRole = [this, &problem](LaunchValidator::PathRole role) -> QWidget * {
        const auto textMatches = [&problem](const QLineEdit *edit) {
            if (!edit->isEnabled()) {
                return false;
            }
            return edit->text() == problem.detail
                   || problem.detail.split(QLatin1Char('\n')).contains(edit->text());
        };
        switch (role) {
        case LaunchValidator::PathRole::HashFile:
            return ui->lineEdit_hashfile;
        case LaunchValidator::PathRole::Wordlist:
            return ui->listWidget_wordlist;
        case LaunchValidator::PathRole::RulesFile:
            for (QLineEdit *rules :
                 {ui->lineEdit_rulesfile_1, ui->lineEdit_rulesfile_2, ui->lineEdit_rulesfile_3}) {
                if (textMatches(rules)) {
                    return rules;
                }
            }
            break;
        case LaunchValidator::PathRole::PcfgRuleset:
            return ui->listWidget_pcfg_rulesets;
        case LaunchValidator::PathRole::Table:
            return ui->listWidget_tables;
        case LaunchValidator::PathRole::MaskFile:
            return ui->lineEdit_mask;
        case LaunchValidator::PathRole::CharsetFile:
            for (QLineEdit *charset : charsetRows(*ui).edits) {
                if (textMatches(charset)) {
                    return charset;
                }
            }
            if (currentAttackMode() == AttackMode::TokenMask) {
                const auto overrides = FeedSettings::charsetOverrides(
                    FeedSettings::splitSettings(ui->lineEdit_tokenmask_extra->text()));
                for (const auto &override : overrides) {
                    if (override.has_value()
                        && (override->value == problem.detail
                            || problem.detail.split(QLatin1Char('\n')).contains(override->value))) {
                        return ui->lineEdit_tokenmask_extra;
                    }
                }
            }
            break;
        default:
            break;
        }
        return nullptr;
    };

    switch (problem.code) {
    case Error::NoHashFile:
        field = ui->lineEdit_hashfile;
        break;
    case Error::NoWordlist:
    case Error::TooManyWordlists:
    case Error::WrongWordlistCount:
    case Error::WordlistMustBeFile:
        field = ui->listWidget_wordlist;
        break;
    case Error::NoTable:
    case Error::InvalidTablePath:
        field = ui->listWidget_tables;
        break;
    case Error::NoMask:
    case Error::MaskTooLong:
    case Error::InvalidMask:
    case Error::MaskNeedsWordMarker:
    case Error::MaskMultipleWordMarkers:
    case Error::MaskQBeforeWord:
    case Error::MaskMultipleQMarks:
    case Error::MaskQWithoutWordlist:
    case Error::SecondWordlistWithoutQ:
    case Error::MaskMarkersNotAllowed:
    case Error::InvalidMaskFile:
    case Error::MaskFileNotAllowed:
    case Error::MaskFileWithCharset:
    case Error::PcfgCharsetWithoutMask:
        field = ui->lineEdit_mask;
        break;
    case Error::InvalidCharsetFile:
        if (problem.charsetFromOverride && currentAttackMode() == AttackMode::TokenMask) {
            field = ui->lineEdit_tokenmask_extra;
        }
        if (field == nullptr) {
            field = fieldForRole(LaunchValidator::PathRole::CharsetFile);
        }
        if (field == nullptr && currentAttackMode() == AttackMode::TokenMask
            && ui->lineEdit_tokenmask_extra->text().contains(problem.detail)) {
            field = ui->lineEdit_tokenmask_extra;
        }
        if (field == nullptr && problem.charsetIndex >= 0
            && static_cast<std::size_t>(problem.charsetIndex) < charsetRows(*ui).edits.size()) {
            QLineEdit *edit = charsetRows(*ui).edits.at(problem.charsetIndex);
            if (edit->isEnabled()) {
                field = edit;
            }
        }
        if (field == nullptr && currentAttackMode() == AttackMode::TokenMask) {
            field = ui->lineEdit_tokenmask_extra;
        }
        break;
    case Error::InvalidCharset:
        if (problem.charsetFromOverride && currentAttackMode() == AttackMode::TokenMask) {
            field = ui->lineEdit_tokenmask_extra;
        }
        if (field == nullptr) {
            field = fieldForRole(LaunchValidator::PathRole::CharsetFile);
        }
        if (field == nullptr && problem.charsetIndex >= 0
            && static_cast<std::size_t>(problem.charsetIndex) < charsetRows(*ui).edits.size()) {
            const std::array<QLineEdit *, 8> edits = charsetRows(*ui).edits;
            QLineEdit *edit = edits.at(problem.charsetIndex);
            if (edit->isEnabled()) {
                field = edit;
            }
        }
        if (field == nullptr && currentAttackMode() == AttackMode::TokenMask) {
            field = ui->lineEdit_tokenmask_extra;
        }
        if (field == nullptr) {
            field = ui->lineEdit_mask;
        }
        break;
    case Error::NoFeed:
        field = ui->lineEdit_feed;
        break;
    case Error::NoHashRecipe:
        field = ui->lineEdit_hash_recipe;
        break;
    case Error::InvalidOutfileFormat:
        field = ui->lineEdit_outfile_format;
        break;
    case Error::InvalidOutfilePath:
        field = ui->lineEdit_outfile;
        break;
    case Error::InvalidCachePath:
        field = ui->lineEdit_cache_path;
        break;
    case Error::InvalidPotfilePath:
        field = ui->lineEdit_potfile_path;
        break;
    case Error::InvalidSkip:
        field = ui->lineEdit_skip;
        break;
    case Error::InvalidLimit:
        field = ui->lineEdit_limit;
        break;
    case Error::InvalidOpenclDeviceTypes:
        field = ui->lineEdit_opencl_device_types;
        break;
    case Error::InvalidCpuAffinity:
        field = ui->lineEdit_cpu_affinity;
        break;
    case Error::InvalidBackendDevices:
        field = ui->lineEdit_backend_devices;
        break;
    case Error::InvalidSessionName:
        field = ui->lineEdit_session;
        break;
    case Error::MissingInput:
        field = fieldForRole(problem.firstRole);
        break;
    case Error::PathCollision:
        field = fieldForRole(problem.firstRole);
        if (field == nullptr) {
            field = fieldForRole(problem.secondRole);
        }
        break;
    case Error::RulesFileMustBeFile:
        field = fieldForRole(LaunchValidator::PathRole::RulesFile);
        break;
    case Error::InvalidPcfgRulesetPath:
        field = ui->listWidget_pcfg_rulesets;
        break;
    // The rest point into Settings or name fields left unfocused here.
    default:
        break;
    }

    if (field == nullptr) {
        return;
    }
    // Focus cannot reach a widget on another tab; show its page first.
    for (int i = 0; i < ui->tabWidget_main->count(); ++i) {
        QWidget *page = ui->tabWidget_main->widget(i);
        if (page != nullptr && page->isAncestorOf(field)) {
            ui->tabWidget_main->setCurrentIndex(i);
            break;
        }
    }
    field->setFocus();
    if (QLineEdit *lineEdit = qobject_cast<QLineEdit *>(field)) {
        lineEdit->selectAll();
    }
}

void MainWindow::showLaunchMessage(const LaunchMessage &message)
{
    QMessageBox box(this);
    box.setIcon(message.icon);
    box.setTextFormat(message.format);
    box.setText(message.text);
    box.exec();
}

void MainWindow::setHashTypeActionsBlocked(bool blocked)
{
    const QString reason = tr("Wait until the hash type list has loaded.");
    const QList<QPair<QWidget *, QString>> widgets{
        {ui->pushButton_start, m_startToolTip},
        {ui->pushButton_copy_clipboard, m_copyToolTip},
    };
    for (const auto &[widget, toolTip] : widgets) {
        widget->setEnabled(!blocked);
        widget->setToolTip(blocked ? reason : toolTip);
    }
    const QList<QPair<QAction *, QString>> actions{
        {ui->actionCopyPowerShellScript, m_copyPowerShellToolTip},
        {ui->actionPotfileCheck, m_potfileCheckToolTip},
    };
    for (const auto &[action, toolTip] : actions) {
        action->setEnabled(!blocked);
        action->setToolTip(blocked ? reason : toolTip);
    }
}

bool MainWindow::refuseWhileHashTypesLoad(const QString &title)
{
    if (!m_hashTypeController->isLoading()) {
        return false;
    }
    showPlainMessage(this, QMessageBox::Information, title,
                     tr("The hash type list is still loading. Wait until it has loaded and try "
                        "again."));
    return true;
}

/*************** Helper ***************/

void MainWindow::commandChanged()
{
    m_commandController->rebuild();
}
