/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "pathlistactions.h"

#include "appconstants.h"
#include "checkeditemlist.h"
#include "pathlistcontroller.h"

#include <QAction>
#include <QFileDialog>
#include <QKeySequence>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QToolButton>

PathListActions::PathListActions(PathListController &controller, QListWidget *list,
                                 QPushButton *addFiles, QPushButton *addFolder, QPushButton *remove,
                                 QToolButton *moveUp, QToolButton *moveDown,
                                 const QString &addFilesTitle, const QString &addFolderTitle,
                                 const QString &removeText, QObject *parent)
    : QObject(parent), m_controller(controller), m_list(list), m_remove(remove), m_moveUp(moveUp),
      m_moveDown(moveDown)
{
    if (addFiles) {
        connect(addFiles, &QPushButton::clicked, this, [this, addFilesTitle] {
            m_controller.addPaths(QFileDialog::getOpenFileNames(m_list->window(), addFilesTitle));
        });
    }
    if (addFolder) {
        connect(addFolder, &QPushButton::clicked, this, [this, addFolderTitle] {
            const QString folder =
                QFileDialog::getExistingDirectory(m_list->window(), addFolderTitle);
            if (!folder.isEmpty()) {
                m_controller.addPaths({folder});
            }
        });
    }
    if (remove) {
        connect(remove, &QPushButton::clicked, this, &PathListActions::removeSelection);
        // The rows are not editable, so Delete needs no editor guard.
        auto *deleteAction = new QAction(m_list);
        deleteAction->setShortcut(QKeySequence::Delete);
        deleteAction->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        QString text = removeText;
        if (text.isEmpty()) {
            const QString name = m_list->accessibleName();
            text = name.isEmpty() ? tr("Remove selected rows") : tr("Remove selected %1").arg(name);
        }
        deleteAction->setText(text);
        deleteAction->setProperty("shortcutGroup", tr("Lists"));
        deleteAction->setProperty("shortcutGroupOrder",
                                  AppConstants::Presentation::ShortcutGroupLists);
        m_list->addAction(deleteAction);
        connect(deleteAction, &QAction::triggered, this, &PathListActions::removeSelection);
    }
    if (moveUp) {
        connect(moveUp, &QToolButton::clicked, this, [this] { m_controller.moveSelected(-1); });
    }
    if (moveDown) {
        connect(moveDown, &QToolButton::clicked, this, [this] { m_controller.moveSelected(1); });
    }
}

void PathListActions::bindNameField(QLineEdit *field, QPushButton *addButton)
{
    m_nameField = field;
    m_textMode = TextMode::PathName;
    connect(field, &QLineEdit::returnPressed, this, &PathListActions::addNameFromField);
    if (addButton) {
        connect(addButton, &QPushButton::clicked, this, &PathListActions::addNameFromField);
    }
}

void PathListActions::bindArgumentField(QLineEdit *field, QPushButton *addButton)
{
    m_nameField = field;
    m_textMode = TextMode::Argument;
    connect(field, &QLineEdit::returnPressed, this, &PathListActions::addNameFromField);
    if (addButton) {
        connect(addButton, &QPushButton::clicked, this, &PathListActions::addNameFromField);
    }
}

void PathListActions::enableRowButtonsOnSelection()
{
    m_selectionControls = true;
    setRowButtonsEnabled(false);
    // Follow selection changes, so keyboard selection enables the buttons too.
    connect(m_list, &QListWidget::itemSelectionChanged, this,
            [this] { setRowButtonsEnabled(!m_list->selectedItems().isEmpty()); });
}

void PathListActions::removeSelection()
{
    if (m_list->selectedItems().isEmpty()) {
        return;
    }
    m_controller.removeSelected();
    if (m_selectionControls) {
        setRowButtonsEnabled(false);
    }
}

void PathListActions::addNameFromField()
{
    if (!m_nameField) {
        return;
    }

    if (m_textMode == TextMode::Argument) {
        const QString argument = m_nameField->text().trimmed();
        if (!argument.isEmpty()) {
            auto *item = new QListWidgetItem(argument, m_list);
            item->setCheckState(Qt::Checked);
            m_nameField->clear();
        }
        return;
    }

    CheckedItemList::addName(m_list, m_nameField->text());
    m_nameField->clear();
}

void PathListActions::setRowButtonsEnabled(bool enabled)
{
    if (m_remove) {
        m_remove->setEnabled(enabled);
    }
    if (m_moveUp) {
        m_moveUp->setEnabled(enabled);
    }
    if (m_moveDown) {
        m_moveDown->setEnabled(enabled);
    }
}
