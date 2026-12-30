/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef DIALOGUTILS_H
#define DIALOGUTILS_H

#include <QLatin1StringView>
#include <QMessageBox>
#include <QString>

class QWidget;

// Where a file dialog starts: a folder the user knows. A bare file name
// would open the dialog in the application's working directory, wherever it
// happened to be started from.
QString suggestedFolder();

// Where a file dialog for an export starts: that folder, with the name the
// application suggests.
QString suggestedExportPath(QLatin1StringView fileName);

// Where a picker for a path field starts: the folder of the field's current
// path when it names one, otherwise the standard folder. A bare inline value
// (a charset such as "abc") is not a path and must not turn into a start
// folder.
QString suggestedStartFolder(const QString &currentValue, const QString &resolvedHashcatPath);

// A message box whose text is never read as markup: it may carry paths and
// names the user chose.
void showPlainMessage(QWidget *parent, QMessageBox::Icon icon, const QString &title,
                      const QString &text);

#endif // DIALOGUTILS_H
