/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "shortcutsdialog.h"

#include "appconstants.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAction>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFont>
#include <QHash>
#include <QHeaderView>
#include <QMenu>
#include <QMenuBar>
#include <QSet>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QVariant>

#include <algorithm>
#include <utility>

namespace
{
// A widget belongs to the root when its parent chain reaches the root. Menus
// are crossed; another window rejects the branch.
bool belongsTo(const QWidget *widget, const QWidget *root)
{
    for (const QWidget *current = widget; current; current = current->parentWidget()) {
        if (current == root) {
            return true;
        }
        if (current->isWindow() && current->windowType() != Qt::Popup) {
            return false;
        }
    }
    return false;
}

bool actionBelongsTo(const QAction *action, const QWidget *root)
{
    const auto associated = action->associatedObjects();
    return std::ranges::any_of(associated, [root](QObject *object) {
        const auto *widget = qobject_cast<QWidget *>(object);
        return widget != nullptr && belongsTo(widget, root);
    });
}

bool shortcutLess(const ShortcutEntry &left, const ShortcutEntry &right)
{
    if (left.scopeOrder != right.scopeOrder) {
        return left.scopeOrder < right.scopeOrder;
    }
    if (left.scope != right.scope) {
        return left.scope < right.scope;
    }
    if (left.groupOrder != right.groupOrder) {
        return left.groupOrder < right.groupOrder;
    }
    if (left.group != right.group) {
        return left.group < right.group;
    }
    return left.description < right.description;
}
} // namespace

QList<ShortcutEntry> collectShortcuts(const QWidget &root)
{
    QList<ShortcutEntry> entries;
    QSet<const QAction *> seen;
    const QString scope = QCoreApplication::translate("ShortcutsDialog", "Main window");

    if (const auto *bar = root.findChild<QMenuBar *>()) {
        const auto menus = bar->findChildren<QMenu *>();
        for (const QMenu *menu : menus) {
            const QString group = normalizeShortcutText(menu->title());
            const auto menuActions = menu->actions();
            for (const QAction *action : menuActions) {
                if (action->isSeparator() || action->shortcut().isEmpty()
                    || !actionBelongsTo(action, &root)) {
                    continue;
                }
                const QString description = normalizeShortcutText(action->text());
                if (description.isEmpty()) {
                    continue;
                }
                seen.insert(action);
                entries.append({scope, group, description, action->shortcut(), 0, 0});
            }
        }
    }

    const auto actions = root.findChildren<QAction *>();
    for (const QAction *action : actions) {
        if (seen.contains(action) || action->isSeparator() || action->shortcut().isEmpty()
            || !actionBelongsTo(action, &root)) {
            continue;
        }
        const QString description = normalizeShortcutText(action->text());
        if (description.isEmpty()) {
            continue;
        }
        QString group = action->property("shortcutGroup").toString();
        if (group.isEmpty()) {
            group = QCoreApplication::translate("ShortcutsDialog", "Other");
        }
        const QVariant groupOrder = action->property("shortcutGroupOrder");
        const int order = groupOrder.isValid() ? groupOrder.toInt()
                                               : AppConstants::Presentation::ShortcutGroupOther;
        entries.append({scope, group, description, action->shortcut(), 0, order});
    }

    const auto buttons = root.findChildren<QAbstractButton *>();
    for (const QAbstractButton *button : buttons) {
        if (button->shortcut().isEmpty() || button->window() != &root) {
            continue;
        }
        QString description = normalizeShortcutText(button->text());
        if (description.isEmpty()) {
            description = normalizeShortcutText(button->accessibleName());
        }
        if (description.isEmpty()) {
            continue;
        }
        QString group = button->property("shortcutGroup").toString();
        if (group.isEmpty()) {
            group = QCoreApplication::translate("ShortcutsDialog", "Command bar");
        }
        const QVariant groupOrder = button->property("shortcutGroupOrder");
        const int order = groupOrder.isValid()
                              ? groupOrder.toInt()
                              : AppConstants::Presentation::ShortcutGroupCommandBar;
        entries.append({scope, group, description, button->shortcut(), 0, order});
    }

    std::ranges::sort(entries, shortcutLess);
    return entries;
}

QList<ShortcutEntry> combinedShortcuts(const QWidget &mainWindow)
{
    QList<ShortcutEntry> entries = collectShortcuts(mainWindow);
    entries += ShortcutRegistry::instance().entries();
    std::ranges::sort(entries, shortcutLess);

    QList<ShortcutEntry> unique;
    unique.reserve(entries.size());
    QSet<QString> seen;
    for (const ShortcutEntry &entry : std::as_const(entries)) {
        // The same key in two scopes stays separate; only exact repeats drop.
        const QString key = entry.scope + QLatin1Char('\x1f') + entry.group + QLatin1Char('\x1f')
                            + entry.description + QLatin1Char('\x1f')
                            + entry.sequence.toString(QKeySequence::PortableText);
        if (seen.contains(key)) {
            continue;
        }
        seen.insert(key);
        unique.append(entry);
    }
    return unique;
}

ShortcutsDialog::ShortcutsDialog(const QList<ShortcutEntry> &entries, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Keyboard shortcuts"));
    setMinimumSize(480, 360);

    auto *layout = new QVBoxLayout(this);

    auto *tree = new QTreeWidget(this);
    tree->setObjectName(QStringLiteral("treeWidget_shortcuts"));
    tree->setAccessibleName(tr("Keyboard shortcuts"));
    tree->setColumnCount(2);
    tree->setHeaderLabels({tr("Action"), tr("Shortcut")});
    tree->setRootIsDecorated(true);
    tree->setAlternatingRowColors(true);
    tree->setSelectionMode(QAbstractItemView::NoSelection);
    tree->setFocusPolicy(Qt::NoFocus);
    tree->header()->setStretchLastSection(false);
    tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    // Populate only once the whole layout exists. Breeze derives an item view's
    // frame width from its parent layout when the view is polished, so filling
    // the tree first would cache no frame and then paint one over the scrollbar.
    layout->addWidget(tree, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    const auto makeSection = [tree](QTreeWidgetItem *parent, const QString &text) {
        auto *section =
            parent ? new QTreeWidgetItem(parent, {text}) : new QTreeWidgetItem(tree, {text});
        section->setFirstColumnSpanned(true);
        section->setExpanded(true);
        QFont font = section->font(0);
        font.setBold(true);
        section->setFont(0, font);
        return section;
    };

    QHash<QString, QTreeWidgetItem *> scopes;
    QHash<QString, QTreeWidgetItem *> groups;
    for (const ShortcutEntry &entry : entries) {
        QTreeWidgetItem *scope = scopes.value(entry.scope);
        if (!scope) {
            scope = makeSection(nullptr, entry.scope);
            scopes.insert(entry.scope, scope);
        }

        const QString groupKey = entry.scope + QLatin1Char('\x1f') + entry.group;
        QTreeWidgetItem *group = groups.value(groupKey);
        if (!group) {
            group = makeSection(scope, entry.group);
            groups.insert(groupKey, group);
        }

        // Keep the right-aligned shortcut off the edge of the column.
        const QString shortcut =
            entry.sequence.toString(QKeySequence::NativeText) + QStringLiteral("  ");
        auto *item = new QTreeWidgetItem(group, {entry.description, shortcut});
        item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
        // The action column elides; keep the full text within reach.
        item->setToolTip(0, entry.description);
    }

    resize(520, 420);
}
