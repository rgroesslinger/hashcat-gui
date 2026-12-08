/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef POTFILERESULTUI_H
#define POTFILERESULTUI_H

#include "potfileexporter.h"
#include "potfiletableview.h"

#include <QCoreApplication>
#include <QList>
#include <QString>

#include <functional>

class QPushButton;

// The presentation pieces the inspector and the cracked-hashes dialog share:
// the export gate, the visible-row mapping and the status fragments.
class PotfileResultUi
{
    Q_DECLARE_TR_FUNCTIONS(PotfileResultUi)

public:
    // Export writes real plaintexts, so it needs the rows revealed unless the
    // table cannot mask them at all.
    [[nodiscard]] static bool exportAllowed(const PotfileTableView &view);

    // The export button state and tooltip for both dialogs.
    static void updateExportButton(QPushButton *button, const QString &toolTip, bool hasRows,
                                   const PotfileTableView &view);

    // The visible rows mapped through makeRow; a row whose source index names
    // no retained entry is skipped.
    [[nodiscard]] static QList<PotfileExporter::Row>
    visibleRows(const PotfileTableView &view, qsizetype entryCount,
                const std::function<PotfileExporter::Row(qsizetype)> &makeRow);

    // Status fragments; empty when the count does not need one.
    [[nodiscard]] static QString showingFirst(qsizetype retained, int total);
    [[nodiscard]] static QString hiddenByFilter(int hidden);
};

#endif // POTFILERESULTUI_H
