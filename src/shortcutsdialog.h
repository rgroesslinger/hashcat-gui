/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef SHORTCUTSDIALOG_H
#define SHORTCUTSDIALOG_H

#include "shortcutregistry.h"

#include <QDialog>
#include <QList>

class QWidget;

// Shortcuts from the widget tree that belong to the root window.
QList<ShortcutEntry> collectShortcuts(const QWidget &root);

// Live main-window scan plus registered dialog shortcuts, sorted and deduplicated.
QList<ShortcutEntry> combinedShortcuts(const QWidget &mainWindow);

class ShortcutsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ShortcutsDialog(const QList<ShortcutEntry> &entries, QWidget *parent = nullptr);
};

#endif // SHORTCUTSDIALOG_H
