/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "maskcontroller.h"

#include "appconstants.h"
#include "charsetrows.h"
#include "commandbuilder.h"
#include "dialogutils.h"
#include "feedsettings.h"
#include "hashcatenvironment.h"
#include "masklibrarydialog.h"
#include "statefile.h"
#include "ui_mainwindow.h"
#include "usermasklibrary.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>

#include <utility>

MaskController::MaskController(Ui::MainWindow &ui, HashcatEnvironment &environment, QObject *parent)
    : QObject(parent), m_ui(&ui), m_environment(&environment)
{
}

void MaskController::connectSignals()
{
    const CharsetRows rows = charsetRows(*m_ui);

    connect(m_ui->pushButton_mask_library, &QPushButton::clicked, this,
            &MaskController::maskLibraryClicked);
    connect(m_ui->pushButton_open_mask_file, &QPushButton::clicked, this,
            &MaskController::openMaskFileClicked);
    for (int i = 0; std::cmp_less(i, rows.browse.size()); ++i) {
        connect(rows.browse.at(i), &QPushButton::clicked, this,
                [this, i] { openCustomCharsetFile(i); });
    }

    // Mask feedback follows every input the mask depends on.
    connect(m_ui->lineEdit_mask, &QLineEdit::textChanged, this, &MaskController::updateFeedback);
    connect(m_ui->checkBox_hex_charset, &QCheckBox::toggled, this, &MaskController::updateFeedback);
    connect(m_ui->comboBox_attack, &QComboBox::currentIndexChanged, this,
            &MaskController::updateFeedback);
    connect(m_ui->lineEdit_tokenmask_extra, &QLineEdit::textChanged, this,
            &MaskController::updateFeedback);
    connect(m_ui->checkBox_increment, &QCheckBox::toggled, this, &MaskController::updateFeedback);
    connect(m_ui->spinBox_increment_min, &QSpinBox::valueChanged, this,
            [this](int) { updateFeedback(); });
    connect(m_ui->spinBox_increment_max, &QSpinBox::valueChanged, this,
            [this](int) { updateFeedback(); });
    for (std::size_t i = 0; i < rows.boxes.size(); ++i) {
        connect(rows.boxes.at(i), &QCheckBox::toggled, this, &MaskController::updateFeedback);
        connect(rows.edits.at(i), &QLineEdit::textChanged, this, &MaskController::updateFeedback);
    }
    if (m_ui->label_mask_feedback != nullptr) {
        m_ui->label_mask_feedback->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_ui->label_mask_feedback->setAccessibleName(tr("Mask problem"));
    }
    updateFeedback();
}

void MaskController::refresh()
{
    updateFeedback();
}

AttackMode MaskController::currentAttackMode() const
{
    return static_cast<AttackMode>(m_ui->comboBox_attack->currentData().toInt());
}

QString MaskController::resolvedPath() const
{
    return m_environment->resolvedPath();
}

std::array<QString, 8> MaskController::currentCharsetValues() const
{
    std::array<QString, 8> values{};
    const CharsetRows rows = charsetRows(*m_ui);
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (rows.boxes.at(i)->isChecked()) {
            values.at(i) = rows.edits.at(i)->text();
        }
    }
    return FeedSettings::applyCharsetOverrides(
        values, currentAttackMode() == AttackMode::TokenMask,
        FeedSettings::splitSettings(m_ui->lineEdit_tokenmask_extra->text()));
}

void MaskController::updateFeedback()
{
    if (m_suppressFeedback) {
        return;
    }
    QLabel *label = m_ui->label_mask_feedback;
    QLabel *icon = m_ui->label_mask_feedback_icon;
    const auto show = [label, icon](const QString &text) {
        label->setText(text);
        // Collapse the row when there is nothing to report instead of
        // reserving its fixed height for an empty warning.
        const bool reporting = !text.isEmpty();
        label->setVisible(reporting);
        icon->setVisible(reporting);
        if (!reporting) {
            icon->clear();
            label->setAccessibleDescription(QString());
        } else {
            icon->setPixmap(
                icon->style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(16, 16));
            label->setAccessibleDescription(text);
        }
    };

    const QString mask = m_ui->lineEdit_mask->text();
    const AttackMode mode = currentAttackMode();
    if (mask.isEmpty() || !CommandBuilder::attackUsesMask(mode)) {
        show(QString());
        return;
    }

    const MaskLibrary::Preset preset = formPreset();
    const MaskLibrary::ValidationOptions options = MaskLibrary::validationOptions(
        mode, m_ui->checkBox_hex_charset->isChecked(), resolvedPath());

    const MaskLibrary::ValidationResult result = MaskLibrary::validatePreset(preset, options);
    show(result.ok() ? QString() : result.message);
}

std::unique_ptr<MaskLibraryDialog> MaskController::makeDialog(QWidget *parent)
{
    const QString resolved = resolvedPath();
    if (!m_store) {
        m_store = std::make_unique<MaskLibraryStore>(StateFile::maskLibraryFilePath(), resolved);
    }
    m_store->setHashcatPath(resolved);

    const QString rawMask = m_ui->lineEdit_mask->text();
    const QString seedNote =
        !rawMask.isEmpty() && MaskLibrary::pathState(rawMask, resolved).exists
            ? tr("The mask field names a file or folder; the builder starts empty.")
            : QString();
    auto dialog = std::make_unique<MaskLibraryDialog>(
        currentAttackMode(), m_ui->checkBox_hex_charset->isChecked(), currentPreset(),
        m_store.get(), parent, seedNote, m_commandPreviewProvider);
    connect(dialog.get(), &MaskLibraryDialog::applyRequested, this, &MaskController::applyPreset);
    return dialog;
}

MaskLibrary::Preset MaskController::formPreset() const
{
    return {m_ui->lineEdit_mask->text(),           currentCharsetValues(),
            m_ui->checkBox_increment->isChecked(), m_ui->spinBox_increment_min->value(),
            m_ui->spinBox_increment_max->value(),  m_ui->checkBox_increment_inverse->isChecked()};
}

MaskLibrary::Preset MaskController::currentPreset() const
{
    MaskLibrary::Preset preset = formPreset();
    // The builder edits literal masks, never mask files.
    if (MaskLibrary::pathState(preset.mask, resolvedPath()).exists) {
        preset.mask.clear();
    }
    return preset;
}

void MaskController::applyPreset(const MaskLibrary::Preset &preset)
{
    // Unused charset rows keep their typed values; an increment-off preset
    // resets the bounds to the hashcat defaults.
    const CharsetRows rows = charsetRows(*m_ui);
    for (std::size_t i = 0; i < preset.charsets.size(); ++i) {
        const bool used = !preset.charsets.at(i).isEmpty();
        rows.boxes.at(i)->setChecked(used);
        if (used) {
            rows.edits.at(i)->setText(preset.charsets.at(i));
        }
    }
    m_ui->checkBox_increment->setChecked(preset.increment);
    if (preset.increment) {
        m_ui->checkBox_increment_inverse->setChecked(preset.incrementInverse);
        m_ui->spinBox_increment_min->setValue(preset.incrementMin);
        m_ui->spinBox_increment_max->setValue(preset.incrementMax);
    } else {
        m_ui->checkBox_increment_inverse->setChecked(false);
        m_ui->spinBox_increment_min->setValue(AppConstants::Defaults::IncrementMin);
        m_ui->spinBox_increment_max->setValue(AppConstants::Defaults::IncrementMax);
    }
    m_ui->lineEdit_mask->setText(preset.mask);
}

void MaskController::maskLibraryClicked()
{
    QWidget *parent = qobject_cast<QWidget *>(this->parent());
    const std::unique_ptr<MaskLibraryDialog> dialog = makeDialog(parent);
    dialog->exec();
}

void MaskController::openMaskFileClicked()
{
    QWidget *window = qobject_cast<QWidget *>(this->parent());
    const QString file = QFileDialog::getOpenFileName(
        window, tr("Open mask file"),
        suggestedStartFolder(m_ui->lineEdit_mask->text(), resolvedPath()),
        MaskLibrary::maskFileFilter());
    if (!file.isEmpty()) {
        m_ui->lineEdit_mask->setText(QDir::toNativeSeparators(file));
    }
}

void MaskController::openCustomCharsetFile(int index)
{
    const CharsetRows rows = charsetRows(*m_ui);
    if (index < 0 || static_cast<std::size_t>(index) >= rows.edits.size()) {
        return;
    }

    QWidget *window = qobject_cast<QWidget *>(this->parent());
    const QString file = QFileDialog::getOpenFileName(
        window, tr("Open charset file"),
        suggestedStartFolder(rows.edits.at(index)->text(), resolvedPath()),
        MaskLibrary::charsetFileFilter(currentAttackMode()));
    if (file.isEmpty()) {
        return;
    }
    rows.boxes.at(index)->setChecked(true);
    rows.edits.at(index)->setText(QDir::toNativeSeparators(file));
}

void MaskController::setSuppressFeedback(bool suppress)
{
    m_suppressFeedback = suppress;
}

void MaskController::setCommandPreviewProvider(
    std::function<QString(const MaskLibrary::Preset &)> previewProvider)
{
    m_commandPreviewProvider = std::move(previewProvider);
}
