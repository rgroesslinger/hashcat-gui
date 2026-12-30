/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MASKTEMPLATEPANEL_H
#define MASKTEMPLATEPANEL_H

#include "masklibrary.h"

#include <QWidget>
#include <functional>
#include <optional>

class MaskLibraryStore;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

// The Templates tab: template tree, details and actions.
class MaskTemplatePanel : public QWidget
{
    Q_OBJECT

public:
    explicit MaskTemplatePanel(
        bool hexCharset, MaskLibraryStore *store,
        std::function<QString(const MaskLibrary::Preset &)> commandPreviewProvider = {},
        QWidget *parent = nullptr);

    void refresh();
    [[nodiscard]] std::optional<MaskLibrary::Template> selectedTemplate() const;
    [[nodiscard]] bool selectedIsUser() const;
    void selectUserTemplate(const QString &name);

signals:
    void applyRequested(const MaskLibrary::Template &entry);
    void editRequested(const MaskLibrary::Template &entry, bool userEntry);
    void renameRequested();
    void deleteRequested();
    void importRequested();
    void exportRequested();

private:
    void rebuildTemplateTree();
    void updateTemplateApply();
    void updateUserButtons();
    [[nodiscard]] QList<MaskLibrary::Template> userTemplates() const;
    [[nodiscard]] bool canEditStore() const;

    bool m_hexCharset;
    MaskLibraryStore *m_store;
    std::function<QString(const MaskLibrary::Preset &)> m_previewProvider;

    QTreeWidget *m_tree = nullptr;
    QLabel *m_storeNote = nullptr;
    QLabel *m_description = nullptr;
    QLabel *m_preset = nullptr;
    QLabel *m_commandCaption = nullptr;
    QLineEdit *m_command = nullptr;
    QPushButton *m_apply = nullptr;
    QPushButton *m_rename = nullptr;
    QPushButton *m_delete = nullptr;
    QPushButton *m_edit = nullptr;
    QPushButton *m_import = nullptr;
    QPushButton *m_export = nullptr;
};

#endif // MASKTEMPLATEPANEL_H
