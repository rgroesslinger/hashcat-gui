/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "potfileresultui.h"

#include "textutils.h"

#include <QPushButton>

bool PotfileResultUi::exportAllowed(const PotfileTableView &view)
{
    return view.isRevealed() || !view.canReveal();
}

void PotfileResultUi::updateExportButton(QPushButton *button, const QString &toolTip, bool hasRows,
                                         const PotfileTableView &view)
{
    const bool exportable = hasRows && exportAllowed(view);
    button->setEnabled(exportable);
    button->setToolTip(exportable ? toolTip : tr("Reveal plaintexts to export the real values."));
}

QList<PotfileExporter::Row>
PotfileResultUi::visibleRows(const PotfileTableView &view, qsizetype entryCount,
                             const std::function<PotfileExporter::Row(qsizetype)> &makeRow)
{
    const QList<PotfileTableView::Row> visible = view.visibleRows();
    QList<PotfileExporter::Row> rows;
    rows.reserve(visible.size());
    for (const PotfileTableView::Row &row : visible) {
        if (row.sourceIndex < 0 || row.sourceIndex >= entryCount) {
            continue;
        }
        rows.append(makeRow(row.sourceIndex));
    }
    return rows;
}

QString PotfileResultUi::showingFirst(qsizetype retained, int total)
{
    if (retained >= total) {
        return {};
    }
    return tr(" · showing first %1 of %2")
        .arg(formatCount(static_cast<int>(retained)), formatCount(total));
}

QString PotfileResultUi::hiddenByFilter(int hidden)
{
    return hidden > 0 ? tr(" · %1 hidden by filter").arg(hidden) : QString();
}
