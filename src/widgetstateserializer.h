/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef WIDGETSTATESERIALIZER_H
#define WIDGETSTATESERIALIZER_H

#include "statewidgets.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class WidgetStateSerializer : public QObject
{
    Q_OBJECT
public:
    explicit WidgetStateSerializer(QObject *parent = nullptr);

    // The state of the registered widgets as a JSON object; the object names
    // are the keys. The ignored widgets are left out: they hold something
    // transient, like the command preview, which is rebuilt from the others.
    static QJsonObject toJson(const StateWidgetLists &widgets,
                              const QStringList &ignoredWidgets = {});

    // The values of a file that could not be applied to the widgets.
    struct ApplyResult {
        // The names no widget claimed: the file was made by another version,
        // or it was edited by hand.
        QStringList unknownKeys;

        // The names whose value is of a type the widget does not take. The
        // widget keeps the value it had: applying what the file holds would
        // change something the user did not ask for.
        QStringList wrongTypes;

        // Numbers outside a spin box's range; the widget clamped them.
        QStringList clampedValues;

        // Combo boxes whose stored identifier no longer exists.
        QStringList unknownComboIds;
    };

    // Applies a JSON object and reports the values that could not be applied.
    // The input is not modified: names are removed from a copy, so the caller
    // can still read the values afterwards (the hash type, for one).
    static ApplyResult applyToWidgets(const QJsonObject &values, const StateWidgetLists &widgets,
                                      const QStringList &ignoredWidgets = {});
};

#endif // WIDGETSTATESERIALIZER_H
