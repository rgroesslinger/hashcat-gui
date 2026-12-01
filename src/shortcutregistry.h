/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef SHORTCUTREGISTRY_H
#define SHORTCUTREGISTRY_H

#include <QKeySequence>
#include <QList>
#include <QString>
#include <QtCore/qnamespace.h>

class QAction;
class QWidget;

struct ShortcutEntry {
    QString scope;
    QString group;
    QString description;
    QKeySequence sequence;
    int scopeOrder = 0;
    int groupOrder = 0;
};

// Strips the mnemonic marker and a trailing ellipsis from a widget's text.
QString normalizeShortcutText(QString text);

// All strings are literals so registration stays static-init safe; translation
// and QKeySequence resolve at read time. (scopeId, id) is the upsert key.
struct ShortcutSpec {
    const char *scopeId = nullptr; // stable id and translation context
    const char *id = nullptr;
    const char *scopeLabel = nullptr;
    const char *group = nullptr;
    const char *label = nullptr;
    const char *key = nullptr;
    int scopeOrder = 0;
    // Uses the platform-native binding when set (e.g. Cmd+C on macOS).
    QKeySequence::StandardKey standardKey = QKeySequence::UnknownKey;
};

// Process-wide catalogue of dialog shortcuts. The main window scans live
// widgets; dialogs register here so Help can list them before they open.
class ShortcutRegistry
{
public:
    static ShortcutRegistry &instance() noexcept;

    static QKeySequence sequence(const char *key);
    static QKeySequence sequence(const ShortcutSpec &spec);
    static QAction *makeAction(QWidget *parent, const ShortcutSpec &spec,
                               Qt::ShortcutContext context = Qt::WindowShortcut);

    // Upserts by (scopeId, id); returns false if any required field is empty.
    bool add(const ShortcutSpec &spec) noexcept;
    [[nodiscard]] QList<ShortcutEntry> entries() const;
    [[nodiscard]] QList<ShortcutEntry> entriesForScope(const QString &scopeId) const;

private:
    ShortcutRegistry() = default;

    QList<ShortcutSpec> m_specs;
};

#endif // SHORTCUTREGISTRY_H
