/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MASKBUILDERPANEL_H
#define MASKBUILDERPANEL_H

#include "maskbuilder.h"
#include "masklibrary.h"

#include <QWidget>
#include <array>
#include <functional>

class QCheckBox;
class QComboBox;
class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QShowEvent;
class QSpinBox;

// The Builder tab: editable state, validation and generated mask preview.
class MaskBuilderPanel : public QWidget
{
    Q_OBJECT

public:
    explicit MaskBuilderPanel(
        bool hexCharset, const MaskLibrary::Preset &seed,
        std::function<QString()> hashcatPathProvider,
        std::function<QString(const MaskLibrary::Preset &)> commandPreviewProvider = {},
        QWidget *parent = nullptr, const QString &seedNote = QString());

    [[nodiscard]] MaskLibrary::Preset preset() const;
    [[nodiscard]] QString mask() const;
    [[nodiscard]] MaskLibrary::ValidationResult validation() const;
    [[nodiscard]] bool isDirty() const;
    [[nodiscard]] bool confirmDiscardChanges();
    [[nodiscard]] bool confirmApplyWithoutSaving();
    void setEditingName(const QString &name);
    [[nodiscard]] QString editingName() const;
    [[nodiscard]] QString description() const;
    void setDescription(const QString &description);
    void markSaved();
    void loadPreset(const MaskLibrary::Preset &preset, const QString &loadError = QString());
    void stopEditing();
    void updateAll();
    void setStoreEditable(bool editable);
    void setStoreNote(const QString &note);

signals:
    void applyRequested(const MaskLibrary::Preset &preset);
    void saveRequested();

private:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void updateBuilder();
    void updateBuilderPositionButtons();
    void updateEditingState();
    void appendTokenItem(MaskLibrary::Pattern::Kind kind, const QString &text);
    void appendBuilderToken(MaskLibrary::Pattern::Kind kind, const QString &text);
    void appendSelectedToken();
    void removeSelectedPosition();
    void moveSelected(int delta);
    void markEdited();
    void syncPositionsFromState();
    void syncBuilderWidgetsFromState();
    void resetToSeed();
    void applyBuilder();

    bool m_hexCharset;
    const MaskLibrary::Preset m_seed;
    const QString m_seedNote;
    std::function<QString()> m_hashcatPath;
    std::function<QString(const MaskLibrary::Preset &)> m_previewProvider;
    MaskBuilderState m_builder;
    QString m_loadError;
    QString m_editingName;
    QString m_descriptionBaseline;
    bool m_storeEditable = true;

    QListWidget *m_positions = nullptr;
    QComboBox *m_token = nullptr;
    std::array<QLineEdit *, 8> m_charsets{};
    QLineEdit *m_literal = nullptr;
    QCheckBox *m_increment = nullptr;
    QSpinBox *m_incrementMin = nullptr;
    QSpinBox *m_incrementMax = nullptr;
    QCheckBox *m_incrementInverse = nullptr;
    QLabel *m_storeNote = nullptr;
    QLineEdit *m_description = nullptr;
    QLabel *m_editing = nullptr;
    QLineEdit *m_mask = nullptr;
    QLabel *m_commandCaption = nullptr;
    QLineEdit *m_command = nullptr;
    QLabel *m_validation = nullptr;
    QPushButton *m_saveTemplate = nullptr;
    QPushButton *m_remove = nullptr;
    QPushButton *m_moveUp = nullptr;
    QPushButton *m_moveDown = nullptr;
    QLabel *m_positionCount = nullptr;
    QPushButton *m_apply = nullptr;
};

#endif // MASKBUILDERPANEL_H
