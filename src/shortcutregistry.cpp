/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "shortcutregistry.h"

#include <QAction>
#include <QCoreApplication>
#include <QWidget>

#include <cstring>

namespace
{
bool isBlank(const char *text)
{
    return text == nullptr || *text == '\0';
}

bool isValid(const ShortcutSpec &spec)
{
    const bool hasKey = !isBlank(spec.key) || spec.standardKey != QKeySequence::UnknownKey;
    return hasKey && !isBlank(spec.scopeId) && !isBlank(spec.id) && !isBlank(spec.scopeLabel)
           && !isBlank(spec.group) && !isBlank(spec.label);
}

ShortcutEntry entryFor(const ShortcutSpec &spec)
{
    ShortcutEntry entry;
    entry.scope = QCoreApplication::translate(spec.scopeId, spec.scopeLabel);
    entry.group = QCoreApplication::translate(spec.scopeId, spec.group);
    entry.description =
        normalizeShortcutText(QCoreApplication::translate(spec.scopeId, spec.label));
    entry.sequence = ShortcutRegistry::sequence(spec);
    entry.scopeOrder = spec.scopeOrder;
    return entry;
}
} // namespace

QString normalizeShortcutText(QString text)
{
    text.remove(QLatin1Char('&'));
    if (text.endsWith(QStringLiteral("…"))) {
        text.chop(1);
    } else if (text.endsWith(QStringLiteral("..."))) {
        text.chop(3);
    }
    return text.trimmed();
}

ShortcutRegistry &ShortcutRegistry::instance() noexcept
{
    // Function-local static: other units' registrations may run first.
    static ShortcutRegistry registry;
    return registry;
}

QKeySequence ShortcutRegistry::sequence(const char *key)
{
    if (isBlank(key)) {
        return {};
    }
    return {QString::fromLatin1(key)};
}

QKeySequence ShortcutRegistry::sequence(const ShortcutSpec &spec)
{
    if (spec.standardKey != QKeySequence::UnknownKey) {
        return {spec.standardKey};
    }
    return sequence(spec.key);
}

QAction *ShortcutRegistry::makeAction(QWidget *parent, const ShortcutSpec &spec,
                                      Qt::ShortcutContext context)
{
    auto *action = new QAction(QCoreApplication::translate(spec.scopeId, spec.label), parent);
    action->setShortcut(sequence(spec));
    action->setShortcutContext(context);
    if (parent != nullptr) {
        parent->addAction(action);
    }
    return action;
}

bool ShortcutRegistry::add(const ShortcutSpec &spec) noexcept
{
    if (!isValid(spec)) {
        return false;
    }
    for (ShortcutSpec &existing : m_specs) {
        if (std::strcmp(existing.scopeId, spec.scopeId) == 0
            && std::strcmp(existing.id, spec.id) == 0) {
            existing = spec;
            return true;
        }
    }
    m_specs.append(spec);
    return true;
}

QList<ShortcutEntry> ShortcutRegistry::entries() const
{
    QList<ShortcutEntry> result;
    result.reserve(m_specs.size());
    for (const ShortcutSpec &spec : m_specs) {
        result.append(entryFor(spec));
    }
    return result;
}

QList<ShortcutEntry> ShortcutRegistry::entriesForScope(const QString &scopeId) const
{
    const QByteArray id = scopeId.toLatin1();
    QList<ShortcutEntry> result;
    for (const ShortcutSpec &spec : m_specs) {
        if (std::strcmp(spec.scopeId, id.constData()) == 0) {
            result.append(entryFor(spec));
        }
    }
    return result;
}
