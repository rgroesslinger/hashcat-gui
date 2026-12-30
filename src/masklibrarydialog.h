/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MASKLIBRARYDIALOG_H
#define MASKLIBRARYDIALOG_H

#include "hashcatoptions.h"
#include "masklibrary.h"

#include <QDialog>
#include <functional>
#include <optional>

class MaskBuilderPanel;
class MaskLibraryStore;
class MaskTemplatePanel;
class QCloseEvent;
class QTabWidget;

// The mask library: the charset reference, ready-to-use templates, the
// position builder and a guide. It applies explicitly - a selection alone
// never overwrites the mask - by announcing the preset to write into the
// attack form.
class MaskLibraryDialog : public QDialog
{
    Q_OBJECT

public:
    // current seeds the builder. The store holds the user's templates and
    // outlives the dialog; without one only the bundled templates are offered.
    MaskLibraryDialog(
        AttackMode mode, bool hexCharset, const MaskLibrary::Preset &current,
        MaskLibraryStore *store = nullptr, QWidget *parent = nullptr,
        const QString &seedNote = QString(),
        std::function<QString(const MaskLibrary::Preset &)> commandPreviewProvider = {});

signals:
    // Emitted once, right before the dialog accepts.
    void applyRequested(const MaskLibrary::Preset &preset);

protected:
    void reject() override;
    void closeEvent(QCloseEvent *event) override;

private:
    void setupReferenceTab(AttackMode mode);
    void setupTemplateTab();
    void setupBuilderTab(const MaskLibrary::Preset &current, const QString &seedNote);
    void setupGuideTab(AttackMode mode);
    // Shows the store's current entries and note.
    void refreshStore();
    void importLibrary();
    void exportLibrary();
    [[nodiscard]] bool canEditStore() const;
    void apply(const MaskLibrary::Preset &preset);
    void applyTemplate(const MaskLibrary::Template &entry);
    void editTemplate(const MaskLibrary::Template &entry, bool userEntry);
    void saveBuilderTemplate();
    void renameSelectedTemplate();
    void deleteSelectedTemplate();
    [[nodiscard]] bool confirmDiscardChanges();
    // The hashcat program relative charset paths resolve against.
    [[nodiscard]] QString hashcatPath() const;

    bool m_hexCharset;
    MaskLibraryStore *const m_store;
    std::function<QString(const MaskLibrary::Preset &)> m_commandPreviewProvider;

    QTabWidget *m_tabs = nullptr;
    MaskTemplatePanel *m_templatePanel = nullptr;
    MaskBuilderPanel *m_builderPanel = nullptr;
    // closeEvent() already confirmed the discard before QDialog may reject().
    bool m_skipDirtyConfirm = false;
};

#endif // MASKLIBRARYDIALOG_H
