/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "commandcontroller.h"

#include "appconstants.h"
#include "commandbuilder.h"
#include "commandpreview.h"
#include "executable.h"
#include "hashinput.h"
#include "optioncollector.h"
#include "settingsmanager.h"
#include "terminalcatalog.h"
#include "ui_mainwindow.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QLineEdit>
#include <QRadioButton>
#include <QSpinBox>

namespace
{
CommandPreview::Dialect previewDialect(const QString &terminal)
{
    return TerminalCatalog::isPowerShell(terminal) ? CommandPreview::Dialect::PowerShell
                                                   : CommandPreview::Dialect::Posix;
}
} // namespace

CommandController::CommandController(Ui::MainWindow &ui, const StateWidgetLists &widgets,
                                     QObject *parent)
    : QObject(parent), m_ui(ui), m_widgets(widgets)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(AppConstants::Hashcat::CommandPreviewDebounceMs);
    connect(&m_timer, &QTimer::timeout, this, &CommandController::rebuild);

    for (QLineEdit *edit : m_widgets.lineEdits) {
        if (edit == m_ui.lineEdit_command || edit == m_ui.lineEdit_feed_argument
            || edit == m_ui.lineEdit_pcfg_ruleset_name) {
            continue;
        }
        connect(edit, &QLineEdit::textChanged, this, &CommandController::scheduleRebuild);
    }
    for (QCheckBox *checkBox : m_widgets.checkBoxes) {
        connect(checkBox, &QAbstractButton::toggled, this, &CommandController::rebuild);
    }
    for (QRadioButton *radioButton : m_widgets.radioButtons) {
        connect(radioButton, &QAbstractButton::toggled, this, &CommandController::rebuild);
    }
    for (QSpinBox *spinBox : m_widgets.spinBoxes) {
        connect(spinBox, &QSpinBox::valueChanged, this, &CommandController::rebuild);
    }
    for (QDoubleSpinBox *spinBox : m_widgets.doubleSpinBoxes) {
        connect(spinBox, &QDoubleSpinBox::valueChanged, this, &CommandController::rebuild);
    }
    for (QComboBox *comboBox : m_widgets.comboBoxes) {
        if (comboBox == m_ui.comboBox_attack) {
            continue;
        }
        connect(comboBox, &QComboBox::currentIndexChanged, this, &CommandController::rebuild);
    }
}

CommandController::Silence::Silence(CommandController &controller) : m_controller(controller)
{
    ++m_controller.m_silenceDepth;
    // A text edit queued before the bulk write must not fire after it.
    m_controller.m_timer.stop();
}

CommandController::Silence::~Silence()
{
    --m_controller.m_silenceDepth;
}

void CommandController::scheduleRebuild()
{
    if (m_silenceDepth > 0) {
        return;
    }
    m_timer.start();
}

void CommandController::rebuild()
{
    m_timer.stop();
    if (m_silenceDepth > 0) {
        return;
    }
    ++m_rebuildCount;

    const QString command = previewText();
    m_ui.lineEdit_command->setText(command);
    m_ui.lineEdit_command->setCursorPosition(0);

    const CommandPreview::Dialect dialect = previewDialect(
        SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::Terminal));
    m_ui.lineEdit_command->setToolTip(CommandPreview::tooltip(command, dialect));
}

QString CommandController::previewText() const
{
    auto &settings = SettingsManager::instance();
    const QString hashcatPath = settings.getKey<QString>(AppConstants::SettingsKeys::HashcatPath);
    const QString binary = hashcatPath.isEmpty() ? QString() : QFileInfo(hashcatPath).fileName();
    const CommandPreview::Dialect dialect =
        previewDialect(settings.getKey<QString>(AppConstants::SettingsKeys::Terminal));
    return CommandPreview::format(binary, arguments(), dialect);
}

HashcatOptions CommandController::collectOptions() const
{
    HashcatOptions options = OptionCollector::collect(
        m_ui,
        SettingsManager::instance().getKey<bool>(AppConstants::SettingsKeys::UseShortParameters));
    // <hash> follows the same rule as the hash-input consumers: only an
    // existing file is a path; everything else is a literal hash.
    const QString hashcatPath = Executable::resolve(
        SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath));
    options.hashInputIsLiteral =
        HashInput::resolve(options.hashFile, hashcatPath).kind == HashInput::Kind::Literal;
    return options;
}

QStringList CommandController::arguments() const
{
    return CommandBuilder::build(collectOptions());
}

int CommandController::rebuildCount() const
{
    return m_rebuildCount;
}
