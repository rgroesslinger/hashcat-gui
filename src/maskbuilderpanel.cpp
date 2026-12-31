/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "maskbuilderpanel.h"

#include "dialogutils.h"
#include "textutils.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <utility>

MaskBuilderPanel::MaskBuilderPanel(
    bool hexCharset, const MaskLibrary::Preset &seed, std::function<QString()> hashcatPathProvider,
    std::function<QString(const MaskLibrary::Preset &)> commandPreviewProvider, QWidget *parent,
    const QString &seedNote)
    : QWidget(parent), m_hexCharset(hexCharset), m_seed(seed), m_seedNote(seedNote),
      m_hashcatPath(std::move(hashcatPathProvider)),
      m_previewProvider(std::move(commandPreviewProvider)), m_storeNote(new QLabel(this))
{
    setObjectName(QStringLiteral("tab_builder"));
    auto *pageLayout = new QVBoxLayout(this);

    m_storeNote->setObjectName(QStringLiteral("label_builder_store_note"));
    m_storeNote->setTextFormat(Qt::PlainText);
    m_storeNote->setWordWrap(true);
    m_storeNote->setVisible(false);
    pageLayout->addWidget(m_storeNote);

    // Editors scroll; the mask preview and actions stay visible.
    auto *scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("scrollArea_builder"));
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    auto *layout = new QVBoxLayout(content);

    auto *descriptionRow = new QHBoxLayout();
    auto *descriptionLabel = new QLabel(tr("Description:"), content);
    m_description = new QLineEdit(content);
    m_description->setObjectName(QStringLiteral("lineEdit_builder_description"));
    m_description->setPlaceholderText(tr("Optional description for the saved template"));
    m_description->setToolTip(
        tr("Optional text shown under the template name in the Templates tab."));
    descriptionLabel->setBuddy(m_description);
    descriptionRow->addWidget(descriptionLabel);
    descriptionRow->addWidget(m_description, 1);
    layout->addLayout(descriptionRow);

    auto *positions = new QGroupBox(tr("Positions"), this);
    auto *positionsLayout = new QVBoxLayout(positions);
    m_positions = new QListWidget(positions);
    m_positions->setObjectName(QStringLiteral("listWidget_builder_positions"));
    m_positions->installEventFilter(this);
    connect(m_positions, &QListWidget::currentRowChanged, this,
            [this](int) { updateBuilderPositionButtons(); });
    positionsLayout->addWidget(m_positions);

    auto *controls = new QHBoxLayout();
    m_token = new QComboBox(positions);
    m_token->setObjectName(QStringLiteral("comboBox_builder_token"));
    m_token->installEventFilter(this);
    for (const MaskLibrary::Charset &charset : MaskLibrary::builtinCharsets()) {
        if (charset.token == QLatin1String("??")) {
            continue;
        }
        m_token->addItem(QStringLiteral("%1  %2").arg(charset.token, charset.range), charset.token);
        const int item = m_token->count() - 1;
        m_token->setItemData(item, static_cast<int>(MaskLibrary::Pattern::Kind::Builtin),
                             Qt::UserRole + 1);
        m_token->setItemData(
            item,
            QStringLiteral("%1 = %2 (%3)").arg(charset.token, charset.characters, charset.range),
            Qt::ToolTipRole);
    }
    for (int i = 1; i <= 8; ++i) {
        m_token->addItem(QStringLiteral("?%1").arg(i), QStringLiteral("?%1").arg(i));
        m_token->setItemData(m_token->count() - 1,
                             static_cast<int>(MaskLibrary::Pattern::Kind::Custom),
                             Qt::UserRole + 1);
    }
    controls->addWidget(m_token);
    auto *addToken = new QPushButton(tr("&Add"), positions);
    addToken->setObjectName(QStringLiteral("pushButton_builder_add"));
    controls->addWidget(addToken);

    m_literal = new QLineEdit(positions);
    m_literal->setObjectName(QStringLiteral("lineEdit_builder_literal"));
    m_literal->setPlaceholderText(tr("Literal text"));
    m_literal->setEnabled(!m_hexCharset);
    controls->addWidget(m_literal, 1);
    auto *addLiteral = new QPushButton(tr("Add &literal"), positions);
    addLiteral->setObjectName(QStringLiteral("pushButton_builder_add_literal"));
    addLiteral->setEnabled(!m_hexCharset);
    controls->addWidget(addLiteral);
    positionsLayout->addLayout(controls);

    auto *rows = new QHBoxLayout();
    m_remove = new QPushButton(tr("&Remove"), positions);
    m_remove->setObjectName(QStringLiteral("pushButton_builder_remove"));
    rows->addWidget(m_remove);
    m_moveUp = new QPushButton(tr("Move &Up"), positions);
    m_moveUp->setObjectName(QStringLiteral("pushButton_builder_move_up"));
    rows->addWidget(m_moveUp);
    m_moveDown = new QPushButton(tr("Move &Down"), positions);
    m_moveDown->setObjectName(QStringLiteral("pushButton_builder_move_down"));
    rows->addWidget(m_moveDown);
    rows->addStretch();
    m_positionCount = new QLabel(positions);
    m_positionCount->setObjectName(QStringLiteral("label_builder_position_count"));
    rows->addWidget(m_positionCount);
    positionsLayout->addLayout(rows);
    layout->addWidget(positions, 1);

    // The mask's ?N slots are edited here.
    auto *charsetBox = new QGroupBox(tr("Custom charsets"), this);
    auto *charsetGrid = new QGridLayout(charsetBox);
    for (int i = 0; std::cmp_less(i, m_charsets.size()); ++i) {
        auto *label = new QLabel(QStringLiteral("?%1:").arg(i + 1), charsetBox);
        auto *edit = new QLineEdit(m_builder.charsets().at(i), charsetBox);
        label->setBuddy(edit);
        edit->setObjectName(QStringLiteral("lineEdit_builder_charset%1").arg(i + 1));
        edit->setPlaceholderText(tr("not set"));
        m_charsets.at(i) = edit;
        connect(edit, &QLineEdit::textChanged, this, [this, i](const QString &text) {
            m_builder.setCharset(static_cast<int>(i), text);
            markEdited();
        });
        auto *browse = new QPushButton(QStringLiteral("…"), charsetBox);
        browse->setFixedWidth(28);
        browse->setToolTip(tr("Choose a charset file for ?%1.").arg(i + 1));
        browse->setObjectName(QStringLiteral("pushButton_builder_charset_browse%1").arg(i + 1));
        browse->setAccessibleName(tr("Open builder charset file %1").arg(i + 1));
        connect(browse, &QPushButton::clicked, this, [this, i] {
            // Brute-force only: byte charset files, never Token Mask lists.
            const QString file = QFileDialog::getOpenFileName(
                this, tr("Open charset file"),
                suggestedStartFolder(m_charsets.at(i)->text(), m_hashcatPath()),
                MaskLibrary::charsetFileFilter(AttackMode::BruteForce));
            if (!file.isEmpty()) {
                m_charsets.at(i)->setText(QDir::toNativeSeparators(file));
            }
        });
        // Four rows, two slots side by side.
        charsetGrid->addWidget(label, i % 4, (i / 4) * 3);
        charsetGrid->addWidget(edit, i % 4, ((i / 4) * 3) + 1);
        charsetGrid->addWidget(browse, i % 4, ((i / 4) * 3) + 2);
    }
    charsetGrid->setColumnStretch(1, 1);
    charsetGrid->setColumnStretch(4, 1);

    // Increment settings are carried by Apply and Save.
    auto *incrementBox = new QGroupBox(tr("Increment"), this);
    auto *incrementRow = new QHBoxLayout(incrementBox);
    m_increment = new QCheckBox(tr("Increment mask length"), incrementBox);
    m_increment->setObjectName(QStringLiteral("checkBox_builder_increment"));
    m_increment->setToolTip(tr("Increment the mask length from the minimum to the maximum."));
    m_increment->setChecked(m_builder.increment());
    incrementRow->addWidget(m_increment);
    auto *minLabel = new QLabel(tr("Min:"), incrementBox);
    incrementRow->addWidget(minLabel);
    m_incrementMin = new QSpinBox(incrementBox);
    minLabel->setBuddy(m_incrementMin);
    m_incrementMin->setObjectName(QStringLiteral("spinBox_builder_increment_min"));
    m_incrementMin->setToolTip(
        tr("Minimum mask length; 0 omits the flag and uses hashcat’s default (1)."));
    m_incrementMin->setRange(0, MaskLibrary::MaxMaskPositions);
    m_incrementMin->setValue(m_builder.incrementMin());
    incrementRow->addWidget(m_incrementMin);
    auto *maxLabel = new QLabel(tr("Max:"), incrementBox);
    incrementRow->addWidget(maxLabel);
    m_incrementMax = new QSpinBox(incrementBox);
    maxLabel->setBuddy(m_incrementMax);
    m_incrementMax->setObjectName(QStringLiteral("spinBox_builder_increment_max"));
    m_incrementMax->setToolTip(
        tr("Maximum mask length; 0 omits the flag and uses hashcat’s default (the mask length)."));
    m_incrementMax->setRange(0, MaskLibrary::MaxMaskPositions);
    m_incrementMax->setValue(m_builder.incrementMax());
    incrementRow->addWidget(m_incrementMax);
    m_incrementInverse = new QCheckBox(tr("Right-to-left"), incrementBox);
    m_incrementInverse->setObjectName(QStringLiteral("checkBox_builder_increment_inverse"));
    m_incrementInverse->setToolTip(
        tr("Grow the mask from the right end instead of the left (hashcat -ii)."));
    m_incrementInverse->setChecked(m_builder.incrementInverse());
    incrementRow->addWidget(m_incrementInverse);
    incrementRow->addStretch();

    // Stacked: side by side the charset edits were squeezed; Increment stays compact.
    layout->addWidget(charsetBox);
    layout->addWidget(incrementBox, 0, Qt::AlignLeft | Qt::AlignTop);

    scroll->setWidget(content);
    pageLayout->addWidget(scroll, 1);

    // Fixed-height viewport so long notices scroll instead of resizing the editor area.
    auto *statusScroll = new QScrollArea(this);
    statusScroll->setObjectName(QStringLiteral("scrollArea_builder_status"));
    statusScroll->setWidgetResizable(true);
    statusScroll->setFrameShape(QFrame::NoFrame);
    statusScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    statusScroll->viewport()->setAutoFillBackground(false);
    auto *status = new QWidget(statusScroll);
    auto *statusLayout = new QVBoxLayout(status);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(2);

    m_editing = new QLabel(status);
    m_editing->setObjectName(QStringLiteral("label_builder_editing"));
    m_editing->setTextFormat(Qt::PlainText);
    m_editing->setWordWrap(true);
    m_editing->setVisible(false);
    statusLayout->addWidget(m_editing);

    m_mask = new QLineEdit(status);
    m_mask->setObjectName(QStringLiteral("lineEdit_builder_mask"));
    m_mask->setReadOnly(true);
    m_mask->setPlaceholderText(tr("(no positions yet)"));
    m_mask->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_mask->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    statusLayout->addWidget(m_mask);

    m_commandCaption = new QLabel(tr("Generated command:"), status);
    m_commandCaption->setObjectName(QStringLiteral("label_builder_command_caption"));
    statusLayout->addWidget(m_commandCaption);
    m_command = new QLineEdit(status);
    m_command->setObjectName(QStringLiteral("lineEdit_builder_command"));
    m_command->setReadOnly(true);
    m_command->setPlaceholderText(tr("Add positions to see the generated command."));
    m_command->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_command->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    statusLayout->addWidget(m_command);

    m_validation = new QLabel(status);
    m_validation->setObjectName(QStringLiteral("label_builder_validation"));
    m_validation->setTextFormat(Qt::PlainText);
    m_validation->setWordWrap(true);
    statusLayout->addWidget(m_validation);
    statusScroll->setWidget(status);
    statusScroll->setFixedHeight(5 * fontMetrics().height());
    pageLayout->addWidget(statusScroll);

    auto *builderWarning = new QLabel(
        tr("“Charset is hex” is checked: literal text is read as hex byte pairs, so applying "
           "and saving are disabled. Close this dialog and uncheck “Charset is hex” to apply "
           "the mask."),
        this);
    builderWarning->setObjectName(QStringLiteral("label_builder_hex_warning"));
    builderWarning->setWordWrap(true);
    builderWarning->setVisible(m_hexCharset);
    pageLayout->addWidget(builderWarning);

    auto *applyRow = new QHBoxLayout();
    applyRow->addStretch();
    auto *resetButton = new QPushButton(tr("Rese&t"), this);
    resetButton->setObjectName(QStringLiteral("pushButton_builder_reset"));
    resetButton->setToolTip(
        tr("Reset the builder to the mask and settings the dialog opened with, leaving "
           "template editing."));
    applyRow->addWidget(resetButton);
    m_saveTemplate = new QPushButton(tr("&Save as template…"), this);
    m_saveTemplate->setObjectName(QStringLiteral("pushButton_builder_save_template"));
    applyRow->addWidget(m_saveTemplate);
    m_apply = new QPushButton(tr("Appl&y mask"), this);
    m_apply->setObjectName(QStringLiteral("pushButton_builder_apply"));
    applyRow->addWidget(m_apply);
    pageLayout->addLayout(applyRow);

    connect(addToken, &QPushButton::clicked, this, &MaskBuilderPanel::appendSelectedToken);
    connect(addLiteral, &QPushButton::clicked, this, [this] {
        if (m_hexCharset) {
            return;
        }
        appendBuilderToken(MaskLibrary::Pattern::Kind::Literal, m_literal->text());
        m_literal->clear();
    });
    connect(m_literal, &QLineEdit::returnPressed, this, [this] {
        if (m_hexCharset) {
            return;
        }
        appendBuilderToken(MaskLibrary::Pattern::Kind::Literal, m_literal->text());
        m_literal->clear();
    });
    connect(m_remove, &QPushButton::clicked, this, &MaskBuilderPanel::removeSelectedPosition);
    connect(m_moveUp, &QPushButton::clicked, this, [this] { moveSelected(-1); });
    connect(m_moveDown, &QPushButton::clicked, this, [this] { moveSelected(1); });
    connect(m_saveTemplate, &QPushButton::clicked, this, [this] { emit saveRequested(); });
    connect(resetButton, &QPushButton::clicked, this, &MaskBuilderPanel::resetToSeed);
    connect(m_apply, &QPushButton::clicked, this, &MaskBuilderPanel::applyBuilder);
    connect(m_description, &QLineEdit::textChanged, this, [this] { updateEditingState(); });

    const auto updateIncrement = [this] {
        const bool on = m_increment->isChecked();
        m_incrementMin->setEnabled(on);
        m_incrementMax->setEnabled(on);
        m_incrementInverse->setEnabled(on);
        m_builder.setIncrement(on, m_incrementMin->value(), m_incrementMax->value(),
                               m_incrementInverse->isChecked());
        updateBuilder();
    };
    connect(m_increment, &QCheckBox::toggled, this, updateIncrement);
    connect(m_incrementMin, &QSpinBox::valueChanged, this, updateIncrement);
    connect(m_incrementMax, &QSpinBox::valueChanged, this, updateIncrement);
    connect(m_incrementInverse, &QCheckBox::toggled, this, updateIncrement);

    loadPreset(seed, seedNote);
}

MaskLibrary::Preset MaskBuilderPanel::preset() const
{
    return m_builder.preset();
}

QString MaskBuilderPanel::mask() const
{
    return m_builder.mask();
}

MaskLibrary::ValidationResult MaskBuilderPanel::validation() const
{
    return m_builder.validation(m_hashcatPath(), m_hexCharset);
}

bool MaskBuilderPanel::isDirty() const
{
    return m_builder.isDirty() || description() != m_descriptionBaseline;
}

bool MaskBuilderPanel::confirmDiscardChanges()
{
    if (!isDirty()) {
        return true;
    }
    QMessageBox confirm(QMessageBox::Question, tr("Mask library"),
                        tr("Discard the changes in the builder?"),
                        QMessageBox::Yes | QMessageBox::No, this);
    confirm.setTextFormat(Qt::PlainText);
    confirm.setDefaultButton(QMessageBox::No);
    return confirm.exec() == QMessageBox::Yes;
}

bool MaskBuilderPanel::confirmApplyWithoutSaving()
{
    if (!isDirty()) {
        return true;
    }
    QMessageBox confirm(QMessageBox::Question, tr("Mask library"),
                        tr("Apply without saving changes to the template?"),
                        QMessageBox::Yes | QMessageBox::No, this);
    confirm.setTextFormat(Qt::PlainText);
    confirm.setDefaultButton(QMessageBox::No);
    return confirm.exec() == QMessageBox::Yes;
}

void MaskBuilderPanel::setEditingName(const QString &name)
{
    m_editingName = name;
    updateEditingState();
}

QString MaskBuilderPanel::editingName() const
{
    return m_editingName;
}

QString MaskBuilderPanel::description() const
{
    return m_description->text().trimmed();
}

void MaskBuilderPanel::setDescription(const QString &description)
{
    const QString normalized = description.trimmed();
    m_descriptionBaseline = normalized;
    m_description->setText(normalized);
    updateEditingState();
}

void MaskBuilderPanel::markSaved()
{
    m_loadError.clear();
    m_editingName.clear();
    m_builder.markClean();
    m_descriptionBaseline = description();
    updateEditingState();
    updateBuilder();
}

void MaskBuilderPanel::loadPreset(const MaskLibrary::Preset &preset, const QString &loadError)
{
    m_loadError = loadError;
    QString error;
    m_builder.setPreset(preset, &error);
    if (!error.isEmpty() && loadError.isEmpty()) {
        m_loadError = error;
    }
    m_descriptionBaseline.clear();
    m_description->clear();
    syncBuilderWidgetsFromState();
}

void MaskBuilderPanel::stopEditing()
{
    m_editingName.clear();
    m_descriptionBaseline.clear();
    m_description->clear();
    updateEditingState();
    updateBuilder();
}

void MaskBuilderPanel::updateAll()
{
    updateBuilder();
}

void MaskBuilderPanel::setStoreEditable(bool editable)
{
    m_storeEditable = editable;
    updateBuilder();
}

void MaskBuilderPanel::setStoreNote(const QString &note)
{
    m_storeNote->setText(note);
    m_storeNote->setVisible(!note.isEmpty());
}

void MaskBuilderPanel::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    // Derive from row height so the minimum scales with fonts and DPI.
    const int rowHeight = qMax(m_positions->sizeHintForRow(0), fontMetrics().height() + 4);
    m_positions->setMinimumHeight(7 * rowHeight);
}

void MaskBuilderPanel::updateBuilderPositionButtons()
{
    const int row = m_positions->currentRow();
    const int count = m_positions->count();
    m_remove->setEnabled(row >= 0);
    m_moveUp->setEnabled(row > 0);
    m_moveDown->setEnabled(row >= 0 && row + 1 < count);
}

void MaskBuilderPanel::updateBuilder()
{
    const QString currentMask = m_builder.mask();
    m_mask->setText(currentMask);
    m_mask->setCursorPosition(0);
    m_mask->setToolTip(escapeRichText(currentMask));

    int positionCount = 0;
    if (!currentMask.isEmpty()) {
        const std::optional<MaskLibrary::Pattern> pattern =
            MaskLibrary::Pattern::parse(currentMask);
        if (pattern) {
            if (const auto positions = pattern->positions(m_hexCharset)) {
                positionCount = static_cast<int>(positions->size());
            }
        }
    }
    m_positionCount->setText(tr("Mask positions: %1").arg(positionCount));

    const QString command = currentMask.isEmpty() || !m_previewProvider
                                ? QString()
                                : m_previewProvider(m_builder.preset());
    m_command->setText(command);
    m_command->setCursorPosition(0);
    m_command->setToolTip(escapeRichText(command));

    QString error;
    if (currentMask.isEmpty()) {
        if (!m_loadError.isEmpty()) {
            error = m_loadError;
        }
    } else {
        const MaskLibrary::ValidationResult result = validation();
        error = result.ok() ? QString() : result.message;
    }
    m_validation->setText(error);

    const bool applies = !currentMask.isEmpty() && error.isEmpty() && !m_hexCharset;
    m_apply->setEnabled(applies);
    m_saveTemplate->setEnabled(applies && m_storeEditable);
    updateBuilderPositionButtons();
    updateEditingState();
}

void MaskBuilderPanel::updateEditingState()
{
    const bool editing = !m_editingName.isEmpty();
    if (editing) {
        m_editing->setText(
            isDirty()
                ? tr("Editing “%1”: unsaved changes are kept only if you save.").arg(m_editingName)
                : tr("Editing “%1”: saving updates this template.").arg(m_editingName));
    } else {
        m_editing->setText(QString());
    }
    m_editing->setVisible(editing);
    m_saveTemplate->setText(editing ? tr("&Save template") : tr("&Save as template…"));
}

void MaskBuilderPanel::appendTokenItem(MaskLibrary::Pattern::Kind kind, const QString &text)
{
    auto *item = new QListWidgetItem(m_positions);
    item->setText(
        MaskLibrary::Pattern::fromTokens({MaskLibrary::Pattern::Token{kind, text}}).toString());
}

void MaskBuilderPanel::appendSelectedToken()
{
    const QString token = m_token->currentData().toString();
    const auto kind =
        static_cast<MaskLibrary::Pattern::Kind>(m_token->currentData(Qt::UserRole + 1).toInt());
    appendBuilderToken(kind, token);
}

void MaskBuilderPanel::removeSelectedPosition()
{
    const int row = m_positions->currentRow();
    if (row < 0) {
        return;
    }
    m_builder.removeToken(row);
    syncPositionsFromState();
    if (m_positions->count() > 0) {
        m_positions->setCurrentRow(qMin(row, m_positions->count() - 1));
    }
    markEdited();
}

void MaskBuilderPanel::appendBuilderToken(MaskLibrary::Pattern::Kind kind, const QString &text)
{
    if (text.isEmpty() || (m_hexCharset && kind == MaskLibrary::Pattern::Kind::Literal)) {
        return;
    }
    m_builder.appendToken(kind, text);
    syncPositionsFromState();
    if (m_positions->count() > 0) {
        m_positions->setCurrentRow(m_positions->count() - 1);
    }
    markEdited();
}

bool MaskBuilderPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        const auto *key = dynamic_cast<QKeyEvent *>(event);
        if (key != nullptr && watched == m_positions
            && (key->key() == Qt::Key_Delete || key->key() == Qt::Key_Backspace)) {
            removeSelectedPosition();
            return true;
        }
        if (key != nullptr && watched == m_token && !m_token->view()->isVisible()
            && (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)) {
            appendSelectedToken();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void MaskBuilderPanel::moveSelected(int delta)
{
    const int row = m_positions->currentRow();
    const int target = row + delta;
    if (row < 0 || target < 0 || target >= m_positions->count()) {
        return;
    }
    m_builder.moveToken(row, target);
    syncPositionsFromState();
    m_positions->setCurrentRow(target);
    markEdited();
}

void MaskBuilderPanel::markEdited()
{
    m_loadError.clear();
    updateBuilder();
}

void MaskBuilderPanel::syncPositionsFromState()
{
    m_positions->clear();
    for (const MaskLibrary::Pattern::Token &token : m_builder.tokens()) {
        appendTokenItem(token.kind, token.text);
    }
}

void MaskBuilderPanel::syncBuilderWidgetsFromState()
{
    syncPositionsFromState();
    for (int i = 0; std::cmp_less(i, m_charsets.size()); ++i) {
        const QSignalBlocker blocker(m_charsets.at(i));
        m_charsets.at(i)->setText(m_builder.charsets().at(i));
    }
    {
        const QSignalBlocker blockCheck(m_increment);
        const QSignalBlocker blockMin(m_incrementMin);
        const QSignalBlocker blockMax(m_incrementMax);
        const QSignalBlocker blockInverse(m_incrementInverse);
        m_increment->setChecked(m_builder.increment());
        m_incrementMin->setValue(m_builder.incrementMin());
        m_incrementMax->setValue(m_builder.incrementMax());
        m_incrementInverse->setChecked(m_builder.incrementInverse());
    }
    const bool on = m_increment->isChecked();
    m_incrementMin->setEnabled(on);
    m_incrementMax->setEnabled(on);
    m_incrementInverse->setEnabled(on);
    updateBuilder();
}

void MaskBuilderPanel::resetToSeed()
{
    if (!confirmDiscardChanges()) {
        return;
    }
    loadPreset(m_seed, m_seedNote);
    stopEditing();
}

void MaskBuilderPanel::applyBuilder()
{
    if (!m_editingName.isEmpty() && isDirty() && !confirmApplyWithoutSaving()) {
        return;
    }
    emit applyRequested(m_builder.preset());
}
