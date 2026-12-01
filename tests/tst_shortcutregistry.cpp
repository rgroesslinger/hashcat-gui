/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "shortcutregistry.h"
#include "shortcutsdialog.h"
#include "testenvironment.h"

#include <QAction>
#include <QDialog>
#include <QKeySequence>
#include <QTreeWidget>
#include <QWidget>

#include <algorithm>

namespace
{
bool hasEntry(const QList<ShortcutEntry> &entries, const QString &scope, const QString &description,
              const QKeySequence &sequence)
{
    return std::ranges::any_of(entries, [&](const ShortcutEntry &entry) {
        return entry.scope == scope && entry.description == description
               && entry.sequence == sequence;
    });
}
} // namespace

class TestShortcutRegistry : public QObject
{
    Q_OBJECT

private slots:
    void registryContainsTheDialogShortcutsBeforeAnyDialog();
    void addUpsertsWithoutRemovingUnrelatedEntries();
    void normalizeShortcutTextStripsMnemonicsAndEllipses();
    void entriesForScopeAreStableAndDoNotDuplicate();
    void combinedShortcutsKeepScopesSeparateAndSorted();
    void standardKeySpecsUseTheNativeSequence();
    void explicitGroupOrderZeroIsNotTreatedAsUnset();
    void mainWindowScanIgnoresChildDialogActions();
    void helpDialogListsMainWindowAndDialogScopes();
};

void TestShortcutRegistry::registryContainsTheDialogShortcutsBeforeAnyDialog()
{
    const ShortcutRegistry &registry = ShortcutRegistry::instance();
    const auto find = [](const QList<ShortcutEntry> &entries, const QString &description) {
        return std::ranges::find_if(entries, [&description](const ShortcutEntry &entry) {
            return entry.description == description;
        });
    };

    const QList<ShortcutEntry> backend =
        registry.entriesForScope(QStringLiteral("BackendInfoDialog"));
    const auto refresh = find(backend, QStringLiteral("Refresh"));
    QVERIFY(refresh != backend.end());
    QCOMPARE(refresh->scope, QStringLiteral("Backend information"));
    QCOMPARE(refresh->group, QStringLiteral("Actions"));
    QCOMPARE(refresh->sequence, QKeySequence(QStringLiteral("F5")));

    const QList<ShortcutEntry> inspector =
        registry.entriesForScope(QStringLiteral("PotfileInspectorDialog"));
    const auto reload = find(inspector, QStringLiteral("Reload"));
    QVERIFY(reload != inspector.end());
    QCOMPARE(reload->scope, QStringLiteral("Potfile inspector"));
    QCOMPARE(reload->sequence, QKeySequence(QStringLiteral("F5")));

    const QList<ShortcutEntry> table = registry.entriesForScope(QStringLiteral("PotfileTableView"));
    const auto copy = find(table, QStringLiteral("Copy selected rows"));
    QVERIFY(copy != table.end());
    QCOMPARE(copy->scope, QStringLiteral("Potfile table"));
    QCOMPARE(copy->sequence, QKeySequence(QStringLiteral("Ctrl+C")));
}

void TestShortcutRegistry::addUpsertsWithoutRemovingUnrelatedEntries()
{
    ShortcutRegistry &registry = ShortcutRegistry::instance();
    const ShortcutSpec first{
        "TestShortcutRegistryUpsert", "first", "Test scope", "Actions", "First", "F6", 90};
    const ShortcutSpec second{
        "TestShortcutRegistryUpsert", "second", "Test scope", "Actions", "Second", "F7", 90};

    QVERIFY(registry.add(first));
    QVERIFY(registry.add(second));
    const QList<ShortcutEntry> before =
        registry.entriesForScope(QStringLiteral("TestShortcutRegistryUpsert"));
    QVERIFY(hasEntry(before, QStringLiteral("Test scope"), QStringLiteral("First"),
                     QKeySequence(QStringLiteral("F6"))));
    QVERIFY(hasEntry(before, QStringLiteral("Test scope"), QStringLiteral("Second"),
                     QKeySequence(QStringLiteral("F7"))));

    ShortcutSpec renamed = first;
    renamed.label = "Renamed";
    renamed.key = "F8";
    QVERIFY(registry.add(renamed));

    const QList<ShortcutEntry> entries =
        registry.entriesForScope(QStringLiteral("TestShortcutRegistryUpsert"));
    QVERIFY(hasEntry(entries, QStringLiteral("Test scope"), QStringLiteral("Renamed"),
                     QKeySequence(QStringLiteral("F8"))));
    QVERIFY(hasEntry(entries, QStringLiteral("Test scope"), QStringLiteral("Second"),
                     QKeySequence(QStringLiteral("F7"))));
    QVERIFY(!hasEntry(entries, QStringLiteral("Test scope"), QStringLiteral("First"),
                      QKeySequence(QStringLiteral("F6"))));
}

void TestShortcutRegistry::normalizeShortcutTextStripsMnemonicsAndEllipses()
{
    QCOMPARE(normalizeShortcutText(QStringLiteral("&Copy…")), QStringLiteral("Copy"));
    QCOMPARE(normalizeShortcutText(QStringLiteral("Copy...")), QStringLiteral("Copy"));
    QCOMPARE(normalizeShortcutText(QStringLiteral("  &Start  ")), QStringLiteral("Start"));
    QCOMPARE(normalizeShortcutText(QStringLiteral("E&xit")), QStringLiteral("Exit"));
    QCOMPARE(normalizeShortcutText(QStringLiteral("Current value")),
             QStringLiteral("Current value"));
}

void TestShortcutRegistry::entriesForScopeAreStableAndDoNotDuplicate()
{
    const ShortcutRegistry &registry = ShortcutRegistry::instance();
    const QList<ShortcutEntry> first = registry.entriesForScope(QStringLiteral("PotfileTableView"));
    const QList<ShortcutEntry> second =
        registry.entriesForScope(QStringLiteral("PotfileTableView"));

    QCOMPARE(first.size(), second.size());
    const auto copy = std::ranges::count_if(first, [](const ShortcutEntry &entry) {
        return entry.description == QStringLiteral("Copy selected rows")
               && entry.sequence == QKeySequence(QStringLiteral("Ctrl+C"));
    });
    QCOMPARE(copy, 1);

    const auto findCopy = [](const QList<ShortcutEntry> &entries) {
        return std::ranges::find_if(entries, [](const ShortcutEntry &entry) {
            return entry.description == QStringLiteral("Copy selected rows");
        });
    };
    const auto firstCopy = findCopy(first);
    const auto secondCopy = findCopy(second);
    QVERIFY(firstCopy != first.end());
    QVERIFY(secondCopy != second.end());
    QCOMPARE(firstCopy->scope, secondCopy->scope);
    QCOMPARE(firstCopy->group, secondCopy->group);
    QCOMPARE(firstCopy->sequence, secondCopy->sequence);
}

void TestShortcutRegistry::combinedShortcutsKeepScopesSeparateAndSorted()
{
    QWidget root;
    auto *action = new QAction(QStringLiteral("&Root action"), &root);
    action->setShortcut(QKeySequence(QStringLiteral("Ctrl+R")));
    action->setProperty("shortcutGroup", QStringLiteral("File"));
    action->setProperty("shortcutGroupOrder", 0);
    root.addAction(action);

    const QList<ShortcutEntry> entries = combinedShortcuts(root);
    QVERIFY(hasEntry(entries, QStringLiteral("Main window"), QStringLiteral("Root action"),
                     QKeySequence(QStringLiteral("Ctrl+R"))));
    QVERIFY(hasEntry(entries, QStringLiteral("Backend information"), QStringLiteral("Refresh"),
                     QKeySequence(QStringLiteral("F5"))));
    QVERIFY(hasEntry(entries, QStringLiteral("Potfile inspector"), QStringLiteral("Reload"),
                     QKeySequence(QStringLiteral("F5"))));
    QVERIFY(hasEntry(entries, QStringLiteral("Potfile table"), QStringLiteral("Copy selected rows"),
                     QKeySequence(QStringLiteral("Ctrl+C"))));

    // The same F5 under two scopes is two entries, not a duplicate.
    int f5 = 0;
    QStringList f5Scopes;
    for (const ShortcutEntry &entry : entries) {
        if (entry.sequence == QKeySequence(QStringLiteral("F5"))) {
            ++f5;
            f5Scopes.append(entry.scope);
        }
    }
    QVERIFY(f5 >= 2);
    QVERIFY(f5Scopes.contains(QStringLiteral("Backend information")));
    QVERIFY(f5Scopes.contains(QStringLiteral("Potfile inspector")));

    for (int i = 1; i < entries.size(); ++i) {
        const ShortcutEntry &previous = entries.at(i - 1);
        const ShortcutEntry &current = entries.at(i);
        if (previous.scopeOrder != current.scopeOrder) {
            QVERIFY(previous.scopeOrder < current.scopeOrder);
            continue;
        }
        if (previous.scope != current.scope) {
            QVERIFY(previous.scope < current.scope);
            continue;
        }
        if (previous.groupOrder != current.groupOrder) {
            QVERIFY(previous.groupOrder < current.groupOrder);
            continue;
        }
        if (previous.group != current.group) {
            QVERIFY(previous.group < current.group);
            continue;
        }
        QVERIFY(previous.description <= current.description);
    }

    const QList<ShortcutEntry> again = combinedShortcuts(root);
    QCOMPARE(again.size(), entries.size());
    for (int i = 0; i < entries.size(); ++i) {
        QCOMPARE(again.at(i).scope, entries.at(i).scope);
        QCOMPARE(again.at(i).group, entries.at(i).group);
        QCOMPARE(again.at(i).description, entries.at(i).description);
        QCOMPARE(again.at(i).sequence, entries.at(i).sequence);
    }
}

void TestShortcutRegistry::standardKeySpecsUseTheNativeSequence()
{
    ShortcutSpec spec{"TestStandardKey", "copy", "Test scope",      "Actions", "Copy",
                      nullptr,           90,     QKeySequence::Copy};
    QCOMPARE(ShortcutRegistry::sequence(spec), QKeySequence(QKeySequence::Copy));

    spec.standardKey = QKeySequence::UnknownKey;
    spec.key = "F9";
    QCOMPARE(ShortcutRegistry::sequence(spec), QKeySequence(QStringLiteral("F9")));
}

void TestShortcutRegistry::explicitGroupOrderZeroIsNotTreatedAsUnset()
{
    QWidget root;
    auto *explicitZero = new QAction(QStringLiteral("Explicit zero"), &root);
    explicitZero->setShortcut(QKeySequence(QStringLiteral("Ctrl+1")));
    explicitZero->setProperty("shortcutGroup", QStringLiteral("Zero"));
    explicitZero->setProperty("shortcutGroupOrder", 0);
    root.addAction(explicitZero);

    auto *unset = new QAction(QStringLiteral("Unset order"), &root);
    unset->setShortcut(QKeySequence(QStringLiteral("Ctrl+2")));
    root.addAction(unset);

    const QList<ShortcutEntry> entries = combinedShortcuts(root);
    const auto find = [&entries](const QString &description) {
        return std::ranges::find_if(entries, [&description](const ShortcutEntry &entry) {
            return entry.description == description;
        });
    };

    const auto explicitEntry = find(QStringLiteral("Explicit zero"));
    QVERIFY(explicitEntry != entries.end());
    QCOMPARE(explicitEntry->groupOrder, 0);

    const auto unsetEntry = find(QStringLiteral("Unset order"));
    QVERIFY(unsetEntry != entries.end());
    QCOMPARE(unsetEntry->groupOrder, 4);
}

void TestShortcutRegistry::mainWindowScanIgnoresChildDialogActions()
{
    QWidget root;
    auto *rootAction = new QAction(QStringLiteral("Root action"), &root);
    rootAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+R")));
    root.addAction(rootAction);

    auto *dialog = new QDialog(&root);
    auto *dialogAction = new QAction(QStringLiteral("Dialog action"), dialog);
    dialogAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+D")));
    dialog->addAction(dialogAction);

    const QList<ShortcutEntry> entries = collectShortcuts(root);
    QVERIFY(hasEntry(entries, QStringLiteral("Main window"), QStringLiteral("Root action"),
                     QKeySequence(QStringLiteral("Ctrl+R"))));
    QVERIFY(std::ranges::none_of(entries, [](const ShortcutEntry &entry) {
        return entry.description == QStringLiteral("Dialog action");
    }));
}

void TestShortcutRegistry::helpDialogListsMainWindowAndDialogScopes()
{
    QWidget root;
    auto *action = new QAction(QStringLiteral("Root action"), &root);
    action->setShortcut(QKeySequence(QStringLiteral("Ctrl+R")));
    root.addAction(action);

    ShortcutsDialog dialog(combinedShortcuts(root));
    auto *tree = dialog.findChild<QTreeWidget *>(QStringLiteral("treeWidget_shortcuts"));
    QVERIFY(tree);

    QStringList scopes;
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        scopes.append(tree->topLevelItem(i)->text(0));
    }
    QVERIFY(scopes.contains(QStringLiteral("Main window")));
    QVERIFY(scopes.contains(QStringLiteral("Backend information")));
    QVERIFY(scopes.contains(QStringLiteral("Potfile inspector")));
    QVERIFY(scopes.contains(QStringLiteral("Potfile table")));
}

int main(int argc, char *argv[])
{
    TestShortcutRegistry test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/true);
}

#include "tst_shortcutregistry.moc"
