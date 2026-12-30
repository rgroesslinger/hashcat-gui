/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "dialogutils.h"

#include "programdirectory.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QWidget>

QString suggestedFolder()
{
    QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (!QFileInfo(folder).isDir()) {
        folder = QDir::homePath();
    }
    return folder;
}

QString suggestedExportPath(QLatin1StringView fileName)
{
    return QDir(suggestedFolder()).filePath(QString(fileName));
}

QString suggestedStartFolder(const QString &currentValue, const QString &resolvedHashcatPath)
{
    const QString value = currentValue.trimmed();
    const bool absolute = QDir::isAbsolutePath(value);
    const bool hasSeparator = value.contains(QLatin1Char('/')) || value.contains(QLatin1Char('\\'));
    if (!value.isEmpty() && (absolute || (hasSeparator && !resolvedHashcatPath.isEmpty()))) {
        const QString resolved =
            absolute ? value : ProgramPath::forHashcat(value, resolvedHashcatPath);
        const QFileInfo info(resolved);
        if (info.exists() && info.isDir()) {
            return info.absoluteFilePath();
        }
        const QFileInfo parent(info.absolutePath());
        if (parent.exists() && parent.isDir()) {
            return parent.absoluteFilePath();
        }
    }
    return suggestedFolder();
}

void showPlainMessage(QWidget *parent, QMessageBox::Icon icon, const QString &title,
                      const QString &text)
{
    QMessageBox box(icon, title, text, QMessageBox::Ok, parent);
    box.setTextFormat(Qt::PlainText);
    box.exec();
}
