/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "sessiontransfer.h"

#include "appconstants.h"
#include "widgetstateserializer.h"

QStringList SessionTransfer::applyToWidgets(const StateFile::Document &document,
                                            const StateWidgetLists &widgets,
                                            const QStringList &ignoredNames)
{
    const WidgetStateSerializer::ApplyResult notApplied =
        WidgetStateSerializer::applyToWidgets(document.values, widgets, ignoredNames);

    QStringList notes = StateFile::versionNotes(document.version, AppConstants::Sessions::Version,
                                                document.otherSections);

    // The notes are only there when there is something to say.
    const QString unknownNote = StateFile::unknownValuesNote(notApplied.unknownKeys);
    if (!unknownNote.isEmpty()) {
        notes << unknownNote;
    }

    const QString wrongTypeNote = StateFile::wrongTypeValuesNote(notApplied.wrongTypes);
    if (!wrongTypeNote.isEmpty()) {
        notes << wrongTypeNote;
    }

    const QString clampedNote = StateFile::clampedValuesNote(notApplied.clampedValues);
    if (!clampedNote.isEmpty()) {
        notes << clampedNote;
    }

    const QString unknownSelectionNote =
        StateFile::unknownSelectionsNote(notApplied.unknownComboIds);
    if (!unknownSelectionNote.isEmpty()) {
        notes << unknownSelectionNote;
    }

    return notes;
}

QJsonObject SessionTransfer::toDocument(const StateWidgetLists &widgets)
{
    return WidgetStateSerializer::toJson(widgets, {AppConstants::Files::PreviewWidget});
}

QString SessionTransfer::newerSessionNote(int fileVersion)
{
    return tr("The session file is in format version %1, but this version reads format version %2, "
              "so the session was not restored. The file was left as it is, so the session of "
              "this run is not stored either. Update hashcat-gui to read it.")
        .arg(fileVersion)
        .arg(AppConstants::Sessions::Version);
}
