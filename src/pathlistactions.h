/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef PATHLISTACTIONS_H
#define PATHLISTACTIONS_H

#include <QObject>
#include <QString>

#include <cstdint>

class PathListController;
class QLineEdit;
class QListWidget;
class QPushButton;
class QToolButton;

// The controls around one path list: add files/folder, remove, move and the
// optional staging field for a typed name.
class PathListActions : public QObject
{
    Q_OBJECT

public:
    PathListActions(PathListController &controller, QListWidget *list, QPushButton *addFiles,
                    QPushButton *addFolder, QPushButton *remove, QToolButton *moveUp,
                    QToolButton *moveDown, const QString &addFilesTitle,
                    const QString &addFolderTitle, const QString &removeText,
                    QObject *parent = nullptr);

    void bindNameField(QLineEdit *field, QPushButton *addButton = nullptr);
    void bindArgumentField(QLineEdit *field, QPushButton *addButton = nullptr);
    void enableRowButtonsOnSelection();
    void addNameFromField();

private:
    enum class TextMode : std::uint8_t { None, PathName, Argument };

    void setRowButtonsEnabled(bool enabled);
    void removeSelection();

    PathListController &m_controller;
    QListWidget *m_list;
    QPushButton *m_remove;
    QToolButton *m_moveUp;
    QToolButton *m_moveDown;
    QLineEdit *m_nameField = nullptr;
    TextMode m_textMode = TextMode::None;
    bool m_selectionControls = false;
};

#endif // PATHLISTACTIONS_H
