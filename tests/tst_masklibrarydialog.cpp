/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "dialogutils.h"
#include "masklibrary.h"
#include "masklibrarydialog.h"
#include "testenvironment.h"
#include "usermasklibrary.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFontMetrics>
#include <QGroupBox>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTabWidget>
#include <QTest>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextFragment>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <memory>
#include <optional>
#include <utility>

namespace
{
template <typename T> T *child(MaskLibraryDialog &dialog, const char *name)
{
    T *widget = dialog.findChild<T *>(QString::fromLatin1(name));
    Q_ASSERT(widget != nullptr);
    return widget;
}

QTreeWidgetItem *templateItem(MaskLibraryDialog &dialog, const QString &title)
{
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    for (QTreeWidgetItemIterator it(tree); *it != nullptr; ++it) {
        if ((*it)->text(0) == title) {
            tree->setCurrentItem(*it);
            (*it)->setSelected(true);
            return *it;
        }
    }
    return nullptr;
}

MaskLibrary::Template userEntry(const QString &name, const QString &mask)
{
    MaskLibrary::Template entry;
    entry.category = MaskLibrary::TemplateCategory::User;
    entry.title = name;
    entry.mask = mask;
    return entry;
}

MaskLibrary::Preset seed(const QString &mask = QString())
{
    MaskLibrary::Preset preset;
    preset.mask = mask;
    return preset;
}

MaskLibrary::Preset incrementSeed(int min, int max, bool inverse)
{
    MaskLibrary::Preset preset;
    preset.increment = true;
    preset.incrementMin = min;
    preset.incrementMax = max;
    preset.incrementInverse = inverse;
    return preset;
}

// A store over a fresh library file holding the given entries.
std::unique_ptr<MaskLibraryStore> makeStore(const QList<MaskLibrary::Template> &entries = {},
                                            const QString &hashcatPath = QString())
{
    static int serial = 0;
    const QString path = TestEnvironment::scratchDir().filePath(
        QStringLiteral("dialog-library-%1.json").arg(++serial));
    QString error;
    if (!UserMaskLibrary::save(path, entries, &error)) {
        QTest::qFail(qPrintable(error), __FILE__, __LINE__);
    }
    return std::make_unique<MaskLibraryStore>(path, hashcatPath);
}

// What the dialog asked to have written into the attack form.
class ApplyRecorder
{
public:
    explicit ApplyRecorder(MaskLibraryDialog &dialog)
    {
        QObject::connect(&dialog, &MaskLibraryDialog::applyRequested, &dialog,
                         [this](const MaskLibrary::Preset &preset) {
                             last = preset;
                             ++count;
                         });
    }
    std::optional<MaskLibrary::Preset> last;
    int count = 0;
};

// Answers the modal dialogs a dialog action opens: an input dialog gets the
// text, a message box is recorded and closed.
class ModalDriver : public QObject
{
public:
    QString inputText;
    QStringList messages;
    bool acceptConfirmation = false;

    void start()
    {
        m_timer.setInterval(10);
        connect(&m_timer, &QTimer::timeout, this, [this] {
            QWidget *modal = QApplication::activeModalWidget();
            if (modal == nullptr) {
                return;
            }
            if (auto *input = qobject_cast<QInputDialog *>(modal)) {
                input->setTextValue(inputText);
                input->accept();
                return;
            }
            if (auto *box = qobject_cast<QMessageBox *>(modal)) {
                messages << box->text();
                if (acceptConfirmation) {
                    if (QAbstractButton *yes = box->button(QMessageBox::Yes)) {
                        yes->click();
                        return;
                    }
                }
                box->close();
            }
        });
        m_timer.start();
    }
    void stop()
    {
        m_timer.stop();
    }

private:
    QTimer m_timer;
};

void addToken(MaskLibraryDialog &dialog, const QString &token)
{
    auto *combo = child<QComboBox>(dialog, "comboBox_builder_token");
    combo->setCurrentIndex(combo->findData(token));
    child<QPushButton>(dialog, "pushButton_builder_add")->click();
}
} // namespace

// The dialog's own contract: template application, builder reordering and
// hex disabling and the edits of the user library.
class TestMaskLibraryDialog : public QObject
{
    Q_OBJECT

private slots:
    void templateApplyCarriesTheWholePreset();
    void selectingATemplateNeverAppliesIt();
    void aNoOpRemoveKeepsTheLoadError();
    void builderAddAndRemoveUpdateTheGeneratedMask();
    void builderApplyWritesTheEscapedMask();
    void hexModeDisablesApplyAndLiteralEditing();
    void dialogHidesTemplatesAndBuilderOutsideBruteForce();
    void builderLoadsTheCurrentMask();
    void aLongMaskDoesNotWidenTheDialog();
    void builderLoadFailureClearsOnAnEdit();
    void userTemplatesAreListedAndApplied();
    void templateRowsShowTheirMasks();
    void mutationsAreGatedBySelectionAndStore();
    void categorySelectionOffersNoEntryActions();
    void renamingToTheCategoryNameSelectsTheEntry();
    void anIncrementPastTheMaskDisablesApplyAndSave();
    void anInvalidTemplateDisablesApply();
    void userTextLabelsStayPlainText();
    void saveAsCreatesAnEntryInTheStore();
    void duplicateUserNameIsRefused();
    void builderCharsetsFeedValidationAndApply();
    void editingATemplateUpdatesItInPlace();
    void invalidIncrementDisablesApplyAndSave();
    void newTemplateRestoresTheInitialSnapshot();
    void resetKeepsTheSeedNote();
    void editClearsAPreviousLoadError();
    void editingIdentityFollowsRenameAndDelete();
    void builderCharsetBrowseKeepsThePath();
    void builderRejectsALiteralMaskPath();
    void dirtyBuilderChangesNeedConfirmation();
    void descriptionEditsMarkTheBuilderDirty();
    void longTemplateMaskDoesNotCrushTheNameColumn();
    void builderLayoutFitsWithoutHorizontalScrollbar();
    void templateDetailsSitBelowTheTree();
    void templateDetailsKeepTheirHeight();
    void emptyTemplateDescriptionIsHidden();
    void guideLinkShowsItsTargetAsTooltip();
    void builderPositionsListShowsSeveralEntries();
    void builderStatusAreaKeepsItsHeight();
    void builderStatusAreaScrollsLongNotices();
    void templateButtonsFitInANarrowDialog();
    void helpTabsScrollInsideASmallDialog();
    void templateAndBuilderShowCommandPreview();
    void maskColumnFitsTheWidestMask();
    void templateDoubleClickOpensTheBuilder();
    void builderMovesPositionsAndCountsMaskPositions();
    void builderCountsHexLiteralsAsBytePairs();
    void builderIncrementControlsExplainThemselves();
    void filePickerStartsInTheFieldFolderOrFallsBack();
    void closeConfirmsDescriptionOnlyEdits();
    void standalonePreviewReflectsHexMode();
    void elidedTemplateNameHasTooltipAndAccessibleText();
    void deleteKeyRemovesSelectedBuilderPosition();
    void enterInTokenComboAddsSelectedToken();
};

void TestMaskLibraryDialog::templateApplyCarriesTheWholePreset()
{
    const auto applyTemplate = [](const QString &title) -> std::optional<MaskLibrary::Preset> {
        MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
        const ApplyRecorder applied(dialog);
        if (templateItem(dialog, title) == nullptr) {
            return std::nullopt;
        }
        child<QPushButton>(dialog, "pushButton_apply_template")->click();
        return applied.last;
    };

    const std::optional<MaskLibrary::Preset> fixed = applyTemplate(QStringLiteral("4-digit PIN"));
    if (!fixed) {
        QFAIL("The 4-digit PIN template did not apply.");
    }
    QCOMPARE(fixed->mask, QStringLiteral("?d?d?d?d"));
    QVERIFY(fixed->charsets.at(0).isEmpty());
    // A fixed-length template turns incrementing off instead of inheriting it.
    QVERIFY(!fixed->increment);

    const std::optional<MaskLibrary::Preset> incrementing =
        applyTemplate(QStringLiteral("Incrementing PIN"));
    if (!incrementing) {
        QFAIL("The Incrementing PIN template did not apply.");
    }
    QVERIFY(incrementing->increment);
    QCOMPARE(incrementing->incrementMin, 4);
    QCOMPARE(incrementing->incrementMax, 8);
}

void TestMaskLibraryDialog::selectingATemplateNeverAppliesIt()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    const ApplyRecorder applied(dialog);

    QVERIFY(templateItem(dialog, QStringLiteral("4-digit PIN")) != nullptr);
    QCOMPARE(applied.count, 0);
    child<QPushButton>(dialog, "pushButton_apply_template")->click();
    QCOMPARE(applied.count, 1);
}

void TestMaskLibraryDialog::aNoOpRemoveKeepsTheLoadError()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(QStringLiteral("?x")));
    auto *validation = child<QLabel>(dialog, "label_builder_validation");
    QVERIFY(!validation->text().isEmpty());

    // Nothing is selected: the click changed nothing and must not count as
    // the first edit that clears the latched error.
    child<QPushButton>(dialog, "pushButton_builder_remove")->click();
    QVERIFY(!validation->text().isEmpty());
}

void TestMaskLibraryDialog::builderAddAndRemoveUpdateTheGeneratedMask()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    auto *token = child<QComboBox>(dialog, "comboBox_builder_token");
    auto *add = child<QPushButton>(dialog, "pushButton_builder_add");
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    auto *mask = child<QLineEdit>(dialog, "lineEdit_builder_mask");
    // The tab scrolls instead of forcing the dialog taller than the screen.
    auto *scroll = child<QScrollArea>(dialog, "scrollArea_builder");
    QVERIFY(scroll->widgetResizable());
    // The actions stay in view instead of scrolling away with the editors.
    for (const char *name : {"pushButton_builder_reset", "pushButton_builder_save_template",
                             "pushButton_builder_apply"}) {
        QVERIFY(!scroll->isAncestorOf(child<QPushButton>(dialog, name)));
    }
    auto *apply = child<QPushButton>(dialog, "pushButton_builder_apply");
    auto *remove = child<QPushButton>(dialog, "pushButton_builder_remove");

    // Nothing selected yet: remove offers nothing.
    QVERIFY(!remove->isEnabled());

    token->setCurrentIndex(token->findData(QStringLiteral("?d")));
    add->click();
    token->setCurrentIndex(token->findData(QStringLiteral("?l")));
    add->click();
    QCOMPARE(mask->text(), QStringLiteral("?d?l"));
    QVERIFY(apply->isEnabled());
    QVERIFY(remove->isEnabled());

    remove->click();
    QCOMPARE(positions->count(), 1);
    QCOMPARE(mask->text(), QStringLiteral("?d"));
}

void TestMaskLibraryDialog::builderApplyWritesTheEscapedMask()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    const ApplyRecorder applied(dialog);

    child<QLineEdit>(dialog, "lineEdit_builder_literal")->setText(QStringLiteral("a?b"));
    child<QPushButton>(dialog, "pushButton_builder_add_literal")->click();
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("a??b"));
    // Literal positions are listed one at a time, with ? escaped.
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    QCOMPARE(positions->count(), 3);
    QCOMPARE(positions->item(0)->text(), QStringLiteral("a"));
    QCOMPARE(positions->item(1)->text(), QStringLiteral("??"));
    QCOMPARE(positions->item(2)->text(), QStringLiteral("b"));

    auto *apply = child<QPushButton>(dialog, "pushButton_builder_apply");
    QVERIFY(apply->isEnabled());
    apply->click();
    if (!applied.last) {
        QFAIL("Apply did not request anything.");
    }
    QCOMPARE(applied.last->mask, QStringLiteral("a??b"));
    QVERIFY((applied.last->charsets == std::array<QString, 8>{}));
    QVERIFY(!applied.last->increment);
    QCOMPARE(applied.last->incrementMin, 0);
    QCOMPARE(applied.last->incrementMax, 0);
    QVERIFY(!applied.last->incrementInverse);
}

void TestMaskLibraryDialog::hexModeDisablesApplyAndLiteralEditing()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, true, seed());
    QVERIFY(templateItem(dialog, QStringLiteral("4-digit PIN")) != nullptr);
    QVERIFY(!child<QPushButton>(dialog, "pushButton_apply_template")->isEnabled());
    QVERIFY(!child<QLabel>(dialog, "label_template_hex_warning")->isHidden());

    auto *literal = child<QLineEdit>(dialog, "lineEdit_builder_literal");
    auto *addLiteral = child<QPushButton>(dialog, "pushButton_builder_add_literal");
    QVERIFY(!literal->isEnabled());
    QVERIFY(!addLiteral->isEnabled());
    QVERIFY(!child<QLabel>(dialog, "label_builder_hex_warning")->isHidden());

    auto *token = child<QComboBox>(dialog, "comboBox_builder_token");
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    token->setCurrentIndex(token->findData(QStringLiteral("?d")));
    child<QPushButton>(dialog, "pushButton_builder_add")->click();
    QCOMPARE(positions->count(), 1);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("?d"));
    QVERIFY(!child<QPushButton>(dialog, "pushButton_builder_apply")->isEnabled());
    QVERIFY(!child<QPushButton>(dialog, "pushButton_builder_save_template")->isEnabled());
    QVERIFY(child<QLabel>(dialog, "label_builder_hex_warning")
                ->text()
                .contains(QStringLiteral("saving")));
    QVERIFY(child<QLabel>(dialog, "label_template_hex_warning")
                ->text()
                .contains(QStringLiteral("shared templates")));

    // The handlers also refuse a literal emitted past the disabled widgets.
    literal->setText(QStringLiteral("41"));
    QMetaObject::invokeMethod(literal, "returnPressed");
    QMetaObject::invokeMethod(addLiteral, "clicked");
    QCOMPARE(positions->count(), 1);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("?d"));
}

// Outside Brute-force the templates and builder tabs do not exist; the
// charset reference and the guide stay in every mode.
void TestMaskLibraryDialog::dialogHidesTemplatesAndBuilderOutsideBruteForce()
{
    for (const AttackMode mode :
         {AttackMode::Hybrid, AttackMode::TokenMask, AttackMode::Straight}) {
        MaskLibraryDialog dialog(mode, false, seed());
        QVERIFY(dialog.findChild<QTreeWidget *>(QStringLiteral("treeWidget_templates")) == nullptr);
        QVERIFY(dialog.findChild<QListWidget *>(QStringLiteral("listWidget_builder_positions"))
                == nullptr);
        auto *tabs = dialog.findChild<QTabWidget *>();
        QVERIFY(tabs != nullptr);
        QCOMPARE(tabs->count(), 2);
        // Without templates the reference stays the first page and is shown.
        QCOMPARE(tabs->currentWidget(),
                 dialog.findChild<QWidget *>(QStringLiteral("tab_reference")));
        // Both long reference texts scroll inside their tab.
        auto *referenceScroll =
            dialog.findChild<QScrollArea *>(QStringLiteral("scrollArea_reference"));
        QVERIFY(referenceScroll != nullptr && referenceScroll->widgetResizable());
        // The guide is longer than the dialog and scrolls inside its tab.
        auto *guideScroll = dialog.findChild<QScrollArea *>(QStringLiteral("scrollArea_guide"));
        QVERIFY(guideScroll != nullptr && guideScroll->widgetResizable());
        auto *guide = dialog.findChild<QTextBrowser *>(QStringLiteral("textBrowser_guide"));
        QVERIFY(guide != nullptr);
        QVERIFY2(!guide->toPlainText().contains(QStringLiteral("Templates tab")),
                 "guide points at hidden tab");
        QVERIFY2(!guide->toPlainText().contains(QStringLiteral("Saved templates")),
                 "guide mentions hidden templates");
    }

    MaskLibraryDialog bruteForce(AttackMode::BruteForce, false, seed());
    auto *bruteForceTabs = bruteForce.findChild<QTabWidget *>();
    QCOMPARE(bruteForceTabs->count(), 4);
    // Templates are the primary entry point where they exist.
    QCOMPARE(bruteForceTabs->currentWidget(),
             bruteForce.findChild<QWidget *>(QStringLiteral("tab_templates")));
    auto *bruteForceGuide =
        bruteForce.findChild<QTextBrowser *>(QStringLiteral("textBrowser_guide"));
    if (bruteForceGuide == nullptr) {
        QFAIL("the Brute-force guide is missing");
    }
    QVERIFY(bruteForceGuide->toPlainText().contains(QStringLiteral("Saved templates")));
}

void TestMaskLibraryDialog::builderLoadsTheCurrentMask()
{
    MaskLibrary::Preset current = seed(QStringLiteral("?l?dabc?1"));
    current.charsets.at(0) = QStringLiteral("abc");
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, current);
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    // The literal run "abc" is split into one row per position.
    QCOMPARE(positions->count(), 6);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(),
             QStringLiteral("?l?dabc?1"));
    QVERIFY(child<QLabel>(dialog, "label_builder_validation")->text().isEmpty());
}

void TestMaskLibraryDialog::aLongMaskDoesNotWidenTheDialog()
{
    // The mask field sits outside the builder's scroll area; a long mask
    // scrolls inside it instead of setting the dialog's minimum width.
    const QString longMask = QStringLiteral("?a").repeated(150);
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(longMask));
    auto *mask = child<QLineEdit>(dialog, "lineEdit_builder_mask");
    QVERIFY(mask->isReadOnly());
    QCOMPARE(mask->text(), longMask);
    dialog.show();
    QCoreApplication::processEvents();
    QVERIFY(mask->fontMetrics().horizontalAdvance(longMask) > mask->width());
    QVERIFY(mask->width() <= dialog.width());
    QVERIFY(dialog.minimumSizeHint().width() < 700);
}

void TestMaskLibraryDialog::builderLoadFailureClearsOnAnEdit()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(QStringLiteral("?x")));
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    auto *validation = child<QLabel>(dialog, "label_builder_validation");
    QCOMPARE(positions->count(), 0);
    QVERIFY(!validation->text().isEmpty());

    // The first edit drops the latched load error and validates normally.
    addToken(dialog, QStringLiteral("?d"));
    QCOMPARE(positions->count(), 1);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("?d"));
    QVERIFY(validation->text().isEmpty());
}

void TestMaskLibraryDialog::userTemplatesAreListedAndApplied()
{
    MaskLibrary::Template entry = userEntry(QStringLiteral("My set"), QStringLiteral("?1?d"));
    entry.charsets.at(0) = QStringLiteral("ab");
    entry.increment = true;
    entry.incrementMin = 1;
    entry.incrementMax = 2;
    entry.incrementInverse = true;

    {
        // No user entries, no "My templates" category.
        MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
        QVERIFY(templateItem(dialog, QStringLiteral("My templates")) == nullptr);
    }

    const auto store = makeStore({entry});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    const ApplyRecorder applied(dialog);

    QTreeWidgetItem *item = templateItem(dialog, QStringLiteral("My set"));
    QVERIFY(item != nullptr);
    QCOMPARE(item->parent()->text(0), QStringLiteral("My templates"));

    child<QPushButton>(dialog, "pushButton_apply_template")->click();
    if (!applied.last) {
        QFAIL("Applying a template did not request anything.");
    }
    QCOMPARE(applied.last->mask, QStringLiteral("?1?d"));
    QCOMPARE(applied.last->charsets.at(0), QStringLiteral("ab"));
    // The inverse flag is part of the preset, not silently dropped.
    QVERIFY(applied.last->increment);
    QCOMPARE(applied.last->incrementMin, 1);
    QCOMPARE(applied.last->incrementMax, 2);
    QVERIFY(applied.last->incrementInverse);
}

void TestMaskLibraryDialog::templateRowsShowTheirMasks()
{
    const auto store = makeStore({userEntry(QStringLiteral("Two digits"), QStringLiteral("?d?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    auto *charsets = child<QLabel>(dialog, "label_template_preset");
    QTreeWidgetItem *pin = templateItem(dialog, QStringLiteral("4-digit PIN"));
    QVERIFY(pin != nullptr);
    QCOMPARE(pin->text(1), QStringLiteral("?d?d?d?d"));
    // No custom charsets: the box is not shown.
    QVERIFY(charsets->isHidden());

    QTreeWidgetItem *custom = templateItem(dialog, QStringLiteral("Vowels and digits"));
    QVERIFY(custom != nullptr);
    QVERIFY(!charsets->isHidden());
    QVERIFY2(charsets->text().contains(QStringLiteral("?1 = aeiou?d")),
             qPrintable(charsets->text()));

    QTreeWidgetItem *user = templateItem(dialog, QStringLiteral("Two digits"));
    QVERIFY(user != nullptr);
    QCOMPARE(user->text(1), QStringLiteral("?d?d"));
}

void TestMaskLibraryDialog::mutationsAreGatedBySelectionAndStore()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());

    auto *rename = child<QPushButton>(dialog, "pushButton_rename_template");
    auto *remove = child<QPushButton>(dialog, "pushButton_delete_template");
    auto *import = child<QPushButton>(dialog, "pushButton_import_mask_library");
    auto *edit = child<QPushButton>(dialog, "pushButton_edit_template");

    // A bundled row never offers rename or delete.
    QVERIFY(templateItem(dialog, QStringLiteral("4-digit PIN")) != nullptr);
    QVERIFY(!rename->isEnabled());
    QVERIFY(!remove->isEnabled());
    // A bundled template can seed the builder, without becoming editable.
    QVERIFY(edit->isEnabled());
    QCOMPARE(edit->text(), QStringLiteral("&Open in builder"));
    edit->click();
    QCOMPARE(child<QListWidget>(dialog, "listWidget_builder_positions")->count(), 4);
    QVERIFY(child<QLabel>(dialog, "label_builder_editing")->isHidden());

    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    QVERIFY(rename->isEnabled());
    QVERIFY(remove->isEnabled());
    QVERIFY(import->isEnabled());
    QVERIFY(edit->isEnabled());
    QCOMPARE(edit->text(), QStringLiteral("&Edit in builder"));

    // An unreadable file makes the store read-only: no mutation is offered,
    // the reason is shown and applying stays possible.
    const QString broken =
        TestEnvironment::scratchDir().filePath(QStringLiteral("unreadable-library.json"));
    QVERIFY(TestEnvironment::writeFile(broken, QByteArrayLiteral("not json")));
    MaskLibraryStore readOnly(broken, QString());
    MaskLibraryDialog locked(AttackMode::BruteForce, false, seed(QStringLiteral("?d")), &readOnly);
    QVERIFY(templateItem(locked, QStringLiteral("4-digit PIN")) != nullptr);
    QVERIFY(!child<QPushButton>(locked, "pushButton_import_mask_library")->isEnabled());
    QVERIFY(!child<QPushButton>(locked, "pushButton_export_mask_library")->isEnabled());
    QVERIFY(!child<QPushButton>(locked, "pushButton_builder_save_template")->isEnabled());
    QVERIFY(!child<QLabel>(locked, "label_store_note")->text().isEmpty());
    QVERIFY(!child<QLabel>(locked, "label_builder_store_note")->isHidden());
    QVERIFY(!child<QLabel>(locked, "label_builder_store_note")->text().isEmpty());
    QVERIFY(child<QPushButton>(locked, "pushButton_apply_template")->isEnabled());
}

void TestMaskLibraryDialog::categorySelectionOffersNoEntryActions()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");

    const QList<QTreeWidgetItem *> categories =
        tree->findItems(QStringLiteral("My templates"), Qt::MatchExactly | Qt::MatchRecursive);
    QCOMPARE(categories.size(), 1);
    tree->setCurrentItem(categories.first());

    // A category is not an entry, even though it is the current item.
    QVERIFY(!child<QPushButton>(dialog, "pushButton_rename_template")->isEnabled());
    QVERIFY(!child<QPushButton>(dialog, "pushButton_delete_template")->isEnabled());
    QVERIFY(!child<QPushButton>(dialog, "pushButton_edit_template")->isEnabled());

    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    QVERIFY(child<QPushButton>(dialog, "pushButton_rename_template")->isEnabled());
    QVERIFY(child<QPushButton>(dialog, "pushButton_delete_template")->isEnabled());
}

void TestMaskLibraryDialog::renamingToTheCategoryNameSelectsTheEntry()
{
    const auto store = makeStore({userEntry(QStringLiteral("Other"), QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    QVERIFY(templateItem(dialog, QStringLiteral("Other")) != nullptr);

    ModalDriver driver;
    driver.inputText = QStringLiteral("My templates");
    driver.start();
    child<QPushButton>(dialog, "pushButton_rename_template")->click();
    driver.stop();

    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    QVERIFY(tree->currentItem() != nullptr);
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("My templates"));
    // The entry, not the category that carries the same text.
    QVERIFY(tree->currentItem()->parent() != nullptr);
    QVERIFY(child<QPushButton>(dialog, "pushButton_apply_template")->isEnabled());
}

void TestMaskLibraryDialog::anIncrementPastTheMaskDisablesApplyAndSave()
{
    const auto store = makeStore();
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    addToken(dialog, QStringLiteral("?d"));
    addToken(dialog, QStringLiteral("?d"));

    child<QCheckBox>(dialog, "checkBox_builder_increment")->setChecked(true);
    child<QSpinBox>(dialog, "spinBox_builder_increment_min")->setValue(5);
    child<QSpinBox>(dialog, "spinBox_builder_increment_max")->setValue(8);

    QVERIFY(!child<QPushButton>(dialog, "pushButton_builder_apply")->isEnabled());
    QVERIFY(!child<QPushButton>(dialog, "pushButton_builder_save_template")->isEnabled());
    // The max is clamped to the mask, so a minimum within it is valid again.
    child<QSpinBox>(dialog, "spinBox_builder_increment_min")->setValue(2);
    QVERIFY(child<QPushButton>(dialog, "pushButton_builder_apply")->isEnabled());
    QVERIFY(child<QPushButton>(dialog, "pushButton_builder_save_template")->isEnabled());
}

void TestMaskLibraryDialog::anInvalidTemplateDisablesApply()
{
    const QString charsetFile =
        TestEnvironment::scratchDir().filePath(QStringLiteral("template-invalid.hcchr"));
    QVERIFY(TestEnvironment::writeFile(charsetFile, QByteArrayLiteral("abc\n")));
    MaskLibrary::Template templateEntry =
        userEntry(QStringLiteral("Broken later"), QStringLiteral("?1"));
    templateEntry.charsets.at(0) = charsetFile;
    const auto store = makeStore({templateEntry});
    QVERIFY(TestEnvironment::writeFile(charsetFile, QByteArray()));

    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    QVERIFY(templateItem(dialog, QStringLiteral("Broken later")) != nullptr);
    auto *apply = child<QPushButton>(dialog, "pushButton_apply_template");
    QVERIFY(!apply->isEnabled());
    QVERIFY(!apply->toolTip().isEmpty());
    ApplyRecorder recorder(dialog);
    apply->click();
    QCOMPARE(recorder.count, 0);
}

void TestMaskLibraryDialog::userTextLabelsStayPlainText()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    // Names, examples, paths and mask text must not be read as markup.
    for (const char *name :
         {"label_store_note", "label_template_description", "label_template_preset",
          "label_builder_editing", "label_builder_validation"}) {
        QCOMPARE(child<QLabel>(dialog, name)->textFormat(), Qt::PlainText);
    }
    QVERIFY(child<QLineEdit>(dialog, "lineEdit_builder_mask")->isReadOnly());
}

void TestMaskLibraryDialog::saveAsCreatesAnEntryInTheStore()
{
    const auto store = makeStore();
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, incrementSeed(1, 1, true), store.get());

    addToken(dialog, QStringLiteral("?d"));
    // The builder's editable charset rows are part of what Save-as captures.
    child<QLineEdit>(dialog, "lineEdit_builder_charset1")->setText(QStringLiteral("abc"));
    const QString description = QStringLiteral("Four hex digits");
    child<QLineEdit>(dialog, "lineEdit_builder_description")->setText(description);
    ModalDriver driver;
    driver.inputText = QStringLiteral("My template");
    driver.start();
    child<QPushButton>(dialog, "pushButton_builder_save_template")->click();
    driver.stop();

    QCOMPARE(store->entries().size(), 1);
    const MaskLibrary::Template saved = store->entries().first();
    QCOMPARE(saved.title, QStringLiteral("My template"));
    QCOMPARE(saved.description, description);
    QCOMPARE(saved.mask, QStringLiteral("?d"));
    QVERIFY(saved.increment);
    // The snapshot of the constructor, not the builder's own idea.
    QCOMPARE(saved.incrementMin, 1);
    QCOMPARE(saved.incrementMax, 1);
    QVERIFY(saved.incrementInverse);
    QCOMPARE(saved.charsets.at(0), QStringLiteral("abc"));
    for (int i = 1; i < 8; ++i) {
        QVERIFY(saved.charsets.at(i).isEmpty());
    }
    // The new entry is listed and selected.
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    QCOMPARE(tree->currentItem()->text(0), QStringLiteral("My template"));
    QCOMPARE(dialog.findChild<QTabWidget *>()->currentWidget()->objectName(),
             QStringLiteral("tab_templates"));
    auto *details = child<QLabel>(dialog, "label_template_description");
    QVERIFY(!details->isHidden());
    QCOMPARE(details->text(), description);
}

void TestMaskLibraryDialog::duplicateUserNameIsRefused()
{
    const auto store = makeStore({userEntry(QStringLiteral("Taken"), QStringLiteral("?d")),
                                  userEntry(QStringLiteral("Other"), QStringLiteral("?l"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    addToken(dialog, QStringLiteral("?d"));

    ModalDriver driver;
    driver.inputText = QStringLiteral(" taken ");
    driver.start();
    child<QPushButton>(dialog, "pushButton_builder_save_template")->click();
    QCOMPARE(store->entries().size(), 2);
    QCOMPARE(driver.messages.size(), 1);

    // Renaming onto another entry's name is refused the same way.
    QVERIFY(templateItem(dialog, QStringLiteral("Other")) != nullptr);
    child<QPushButton>(dialog, "pushButton_rename_template")->click();
    driver.stop();
    QCOMPARE(store->entries().at(1).title, QStringLiteral("Other"));
    QCOMPARE(driver.messages.size(), 2);
    for (const QString &message : std::as_const(driver.messages)) {
        QVERIFY2(message.contains(QStringLiteral("already exists")), qPrintable(message));
    }
}

void TestMaskLibraryDialog::builderCharsetsFeedValidationAndApply()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    const ApplyRecorder applied(dialog);

    auto *charset = child<QLineEdit>(dialog, "lineEdit_builder_charset1");
    // An invalid expansion blocks Apply even when the mask itself parses.
    charset->setText(QStringLiteral("?x"));
    addToken(dialog, QStringLiteral("?1"));
    QVERIFY(!child<QLabel>(dialog, "label_builder_validation")->text().isEmpty());
    QVERIFY(!child<QPushButton>(dialog, "pushButton_builder_apply")->isEnabled());

    charset->setText(QStringLiteral("abc"));
    // The live snapshot feeds the validation.
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("?1"));
    QVERIFY(child<QLabel>(dialog, "label_builder_validation")->text().isEmpty());
    QVERIFY(child<QPushButton>(dialog, "pushButton_builder_apply")->isEnabled());
    child<QPushButton>(dialog, "pushButton_builder_apply")->click();
    if (!applied.last) {
        QFAIL("Apply did not request anything.");
    }
    QCOMPARE(applied.last->charsets.at(0), QStringLiteral("abc"));
}

void TestMaskLibraryDialog::editingATemplateUpdatesItInPlace()
{
    MaskLibrary::Template entry = userEntry(QStringLiteral("Mine"), QStringLiteral("?d?1"));
    entry.charsets.at(0) = QStringLiteral("ab");
    entry.increment = true;
    entry.incrementMin = 1;
    entry.incrementMax = 2;
    entry.incrementInverse = true;
    entry.description = QStringLiteral("Stored description");
    const auto store = makeStore({entry});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());

    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    auto *edit = child<QPushButton>(dialog, "pushButton_edit_template");
    QVERIFY(edit->isEnabled());
    edit->click();

    // The builder holds the stored entry, increment included.
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    QCOMPARE(positions->count(), 2);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_charset1")->text(), QStringLiteral("ab"));
    QVERIFY(child<QCheckBox>(dialog, "checkBox_builder_increment")->isChecked());
    QCOMPARE(child<QSpinBox>(dialog, "spinBox_builder_increment_min")->value(), 1);
    QCOMPARE(child<QSpinBox>(dialog, "spinBox_builder_increment_max")->value(), 2);
    QVERIFY(child<QCheckBox>(dialog, "checkBox_builder_increment_inverse")->isChecked());
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_description")->text(),
             QStringLiteral("Stored description"));
    QCOMPARE(child<QPushButton>(dialog, "pushButton_builder_save_template")->text(),
             QStringLiteral("&Save template"));

    addToken(dialog, QStringLiteral("?l"));
    child<QLineEdit>(dialog, "lineEdit_builder_description")->setText(QStringLiteral("Edited"));
    // No name prompt while editing: the entry is updated directly.
    child<QPushButton>(dialog, "pushButton_builder_save_template")->click();

    QCOMPARE(store->entries().size(), 1);
    const MaskLibrary::Template updated = store->entries().first();
    QCOMPARE(updated.title, QStringLiteral("Mine"));
    QCOMPARE(updated.description, QStringLiteral("Edited"));
    QCOMPARE(updated.mask, QStringLiteral("?d?1?l"));
    QCOMPARE(updated.incrementMin, 1);
    QCOMPARE(updated.incrementMax, 2);
    QVERIFY(updated.incrementInverse);
    // Back to the new-template mode after a successful save.
    QCOMPARE(child<QPushButton>(dialog, "pushButton_builder_save_template")->text(),
             QStringLiteral("&Save as template…"));
}

void TestMaskLibraryDialog::invalidIncrementDisablesApplyAndSave()
{
    const auto store = makeStore();
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, incrementSeed(2, 5, false),
                             store.get());
    addToken(dialog, QStringLiteral("?d"));
    addToken(dialog, QStringLiteral("?d"));

    auto *apply = child<QPushButton>(dialog, "pushButton_builder_apply");
    auto *save = child<QPushButton>(dialog, "pushButton_builder_save_template");
    auto *validation = child<QLabel>(dialog, "label_builder_validation");
    QVERIFY(apply->isEnabled());
    QVERIFY(save->isEnabled());

    child<QSpinBox>(dialog, "spinBox_builder_increment_min")->setValue(3);
    child<QSpinBox>(dialog, "spinBox_builder_increment_max")->setValue(2);
    QVERIFY(!validation->text().isEmpty());
    QVERIFY(!apply->isEnabled());
    QVERIFY(!save->isEnabled());

    // Without incrementing the bounds are not used.
    child<QCheckBox>(dialog, "checkBox_builder_increment")->setChecked(false);
    QVERIFY(validation->text().isEmpty());
    QVERIFY(apply->isEnabled());
    QVERIFY(save->isEnabled());

    child<QCheckBox>(dialog, "checkBox_builder_increment")->setChecked(true);
    QVERIFY(!apply->isEnabled());
    child<QSpinBox>(dialog, "spinBox_builder_increment_min")->setValue(2);
    child<QSpinBox>(dialog, "spinBox_builder_increment_max")->setValue(5);
    QVERIFY(validation->text().isEmpty());
    QVERIFY(apply->isEnabled());
    QVERIFY(save->isEnabled());
}

void TestMaskLibraryDialog::newTemplateRestoresTheInitialSnapshot()
{
    MaskLibrary::Template entry = userEntry(QStringLiteral("Mine"), QStringLiteral("?1"));
    entry.charsets.at(0) = QStringLiteral("other");
    entry.increment = false;
    const auto store = makeStore({entry});

    MaskLibrary::Preset current = incrementSeed(1, 3, true);
    current.mask = QStringLiteral("?d");
    current.charsets.at(0) = QStringLiteral("abcd");
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, current, store.get());
    // The reset is available while experimenting, not only while editing.
    auto *newButton = child<QPushButton>(dialog, "pushButton_builder_reset");
    QVERIFY(!newButton->isHidden());

    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_charset1")->text(),
             QStringLiteral("other"));
    QVERIFY(!child<QCheckBox>(dialog, "checkBox_builder_increment")->isChecked());

    newButton->click();

    // The whole snapshot returns, the seed mask's position included.
    QCOMPARE(child<QListWidget>(dialog, "listWidget_builder_positions")->count(), 1);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("?d"));
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_charset1")->text(), QStringLiteral("abcd"));
    QVERIFY(child<QCheckBox>(dialog, "checkBox_builder_increment")->isChecked());
    QCOMPARE(child<QSpinBox>(dialog, "spinBox_builder_increment_min")->value(), 1);
    QCOMPARE(child<QSpinBox>(dialog, "spinBox_builder_increment_max")->value(), 3);
    QVERIFY(child<QCheckBox>(dialog, "checkBox_builder_increment_inverse")->isChecked());
    QVERIFY(child<QLabel>(dialog, "label_builder_editing")->isHidden());
    QCOMPARE(child<QPushButton>(dialog, "pushButton_builder_save_template")->text(),
             QStringLiteral("&Save as template…"));
}

void TestMaskLibraryDialog::resetKeepsTheSeedNote()
{
    const auto store = makeStore();
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get(), nullptr,
                             QStringLiteral("The mask field names a file; the builder starts "
                                            "empty."));
    auto *validation = child<QLabel>(dialog, "label_builder_validation");
    QVERIFY(validation->text().contains(QStringLiteral("names a file")));

    child<QLineEdit>(dialog, "lineEdit_builder_literal")->setText(QStringLiteral("a"));
    child<QPushButton>(dialog, "pushButton_builder_add_literal")->click();
    QVERIFY(validation->text().isEmpty());

    ModalDriver discardDriver;
    discardDriver.acceptConfirmation = true;
    discardDriver.start();
    child<QPushButton>(dialog, "pushButton_builder_reset")->click();
    discardDriver.stop();
    QVERIFY(validation->text().contains(QStringLiteral("names a file")));
}

void TestMaskLibraryDialog::editClearsAPreviousLoadError()
{
    const auto store = makeStore();
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(QStringLiteral("?x")),
                             store.get());
    auto *validation = child<QLabel>(dialog, "label_builder_validation");
    QVERIFY(!validation->text().isEmpty());
    QVERIFY(templateItem(dialog, QStringLiteral("4-digit PIN")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    QVERIFY(validation->text().isEmpty());
}

void TestMaskLibraryDialog::editingIdentityFollowsRenameAndDelete()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());

    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    auto *editing = child<QLabel>(dialog, "label_builder_editing");
    QVERIFY(editing->text().contains(QStringLiteral("Mine")));

    ModalDriver renameDriver;
    renameDriver.inputText = QStringLiteral("Renamed");
    renameDriver.start();
    child<QPushButton>(dialog, "pushButton_rename_template")->click();
    renameDriver.stop();
    QVERIFY(editing->text().contains(QStringLiteral("Renamed")));
    QCOMPARE(child<QPushButton>(dialog, "pushButton_builder_save_template")->text(),
             QStringLiteral("&Save template"));

    // Saving updates the renamed entry, not the old identity.
    addToken(dialog, QStringLiteral("?l"));
    child<QPushButton>(dialog, "pushButton_builder_save_template")->click();
    QCOMPARE(store->entries().size(), 1);
    QCOMPARE(store->entries().first().title, QStringLiteral("Renamed"));
    QCOMPARE(store->entries().first().mask, QStringLiteral("?d?l"));
    QVERIFY(editing->isHidden());

    QVERIFY(templateItem(dialog, QStringLiteral("Renamed")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    QVERIFY(!editing->isHidden());

    ModalDriver deleteDriver;
    deleteDriver.acceptConfirmation = true;
    deleteDriver.start();
    child<QPushButton>(dialog, "pushButton_delete_template")->click();
    deleteDriver.stop();
    QVERIFY(store->entries().isEmpty());
    QVERIFY(editing->isHidden());
    QCOMPARE(child<QPushButton>(dialog, "pushButton_builder_save_template")->text(),
             QStringLiteral("&Save as template…"));
}

void TestMaskLibraryDialog::builderCharsetBrowseKeepsThePath()
{
    const auto store = makeStore();
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());

    const QString plain =
        TestEnvironment::scratchDir().filePath(QStringLiteral("builder-browse.hcchr"));
    QVERIFY(TestEnvironment::writeFile(plain, QByteArrayLiteral("abc\n")));
    TestEnvironment::ModalRecorder recorder;
    recorder.pickFile = plain;
    recorder.start();
    child<QPushButton>(dialog, "pushButton_builder_charset_browse1")->click();
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_charset1")->text(),
             QDir::toNativeSeparators(plain));
}

void TestMaskLibraryDialog::builderRejectsALiteralMaskPath()
{
    const QString file =
        TestEnvironment::scratchDir().filePath(QStringLiteral("literal-mask-path.hcmask"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("?d\n")));

    const auto store = makeStore();
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    child<QLineEdit>(dialog, "lineEdit_builder_literal")->setText(file);
    child<QPushButton>(dialog, "pushButton_builder_add_literal")->click();
    QVERIFY(!child<QLabel>(dialog, "label_builder_validation")->text().isEmpty());
    QVERIFY(!child<QPushButton>(dialog, "pushButton_builder_apply")->isEnabled());
    QVERIFY(!child<QPushButton>(dialog, "pushButton_builder_save_template")->isEnabled());
}

void TestMaskLibraryDialog::dirtyBuilderChangesNeedConfirmation()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    addToken(dialog, QStringLiteral("?l"));

    auto *newButton = child<QPushButton>(dialog, "pushButton_builder_reset");
    {
        ModalDriver discardDriver;
        discardDriver.acceptConfirmation = false;
        discardDriver.start();
        newButton->click();
        discardDriver.stop();
        QCOMPARE(child<QListWidget>(dialog, "listWidget_builder_positions")->count(), 2);
    }
    {
        ModalDriver discardDriver;
        discardDriver.acceptConfirmation = true;
        discardDriver.start();
        newButton->click();
        discardDriver.stop();
        QCOMPARE(child<QListWidget>(dialog, "listWidget_builder_positions")->count(), 0);
        QVERIFY(child<QLabel>(dialog, "label_builder_editing")->isHidden());
    }

    // Applying after editing a stored template warns about the unsaved edit,
    // but still applies the changed mask.
    const ApplyRecorder applied(dialog);
    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    addToken(dialog, QStringLiteral("?l"));
    auto *apply = child<QPushButton>(dialog, "pushButton_builder_apply");
    {
        ModalDriver applyDriver;
        applyDriver.acceptConfirmation = false;
        applyDriver.start();
        apply->click();
        applyDriver.stop();
        QCOMPARE(applied.count, 0);
        QVERIFY2(applyDriver.messages.join(QLatin1Char('\n'))
                     .contains(QStringLiteral("Apply without saving changes to the template?")),
                 qPrintable(applyDriver.messages.join(QLatin1Char('\n'))));
    }
    {
        ModalDriver applyDriver;
        applyDriver.acceptConfirmation = true;
        applyDriver.start();
        apply->click();
        applyDriver.stop();
        QCOMPARE(applied.count, 1);
        if (!applied.last) {
            QFAIL("No applied preset was recorded.");
        }
        QCOMPARE(applied.last->mask, QStringLiteral("?d?l"));
    }
}

void TestMaskLibraryDialog::descriptionEditsMarkTheBuilderDirty()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();

    auto *description = child<QLineEdit>(dialog, "lineEdit_builder_description");
    auto *editing = child<QLabel>(dialog, "label_builder_editing");
    QVERIFY(!editing->text().contains(QStringLiteral("unsaved changes")));
    description->setText(QStringLiteral("Only the description changed"));
    QVERIFY(editing->text().contains(QStringLiteral("unsaved changes")));

    {
        // Description-only edits need the same discard confirmation as mask edits.
        ModalDriver discardDriver;
        discardDriver.acceptConfirmation = false;
        discardDriver.start();
        child<QPushButton>(dialog, "pushButton_builder_reset")->click();
        discardDriver.stop();
        QVERIFY(discardDriver.messages.join(QLatin1Char('\n'))
                    .contains(QStringLiteral("Discard the changes in the builder?")));
        QCOMPARE(description->text(), QStringLiteral("Only the description changed"));
        QVERIFY(editing->text().contains(QStringLiteral("unsaved changes")));
    }
    {
        ModalDriver discardDriver;
        discardDriver.acceptConfirmation = true;
        discardDriver.start();
        child<QPushButton>(dialog, "pushButton_builder_reset")->click();
        discardDriver.stop();
        QVERIFY(description->text().isEmpty());
        QVERIFY(editing->isHidden());
    }
}

void TestMaskLibraryDialog::longTemplateMaskDoesNotCrushTheNameColumn()
{
    const QString longMask = QStringLiteral("?d").repeated(150);
    const QString longName = QStringLiteral("N").repeated(120);
    const auto store = makeStore({userEntry(QStringLiteral("Long mask"), longMask),
                                  userEntry(longName, QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    dialog.resize(1000, 700);
    dialog.show();
    QCoreApplication::processEvents();
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    QVERIFY(tree->columnWidth(0) > 220);
    QVERIFY(tree->columnWidth(1) <= 220);
    QVERIFY(tree->columnWidth(1) < tree->viewport()->width());

    QTreeWidgetItem *longItem = nullptr;
    for (QTreeWidgetItemIterator it(tree); *it != nullptr; ++it) {
        if ((*it)->text(0) == QStringLiteral("Long mask")) {
            longItem = *it;
            break;
        }
    }
    if (longItem == nullptr) {
        QFAIL("the long-mask template is missing");
    }
    QCOMPARE(longItem->toolTip(1), longMask);
    QCOMPARE(longItem->data(1, Qt::AccessibleTextRole).toString(), longMask);
    QTreeWidgetItem *longNameItem = nullptr;
    for (QTreeWidgetItemIterator it(tree); *it != nullptr; ++it) {
        if ((*it)->text(0) == longName) {
            longNameItem = *it;
            break;
        }
    }
    if (longNameItem == nullptr) {
        QFAIL("the long-name template is missing");
    }
    QCOMPARE(longNameItem->toolTip(0), longName);
    QCOMPARE(longNameItem->data(0, Qt::AccessibleTextRole).toString(), longName);
}

void TestMaskLibraryDialog::maskColumnFitsTheWidestMask()
{
    // The column is measured while the categories are expanded; measured
    // collapsed it fell back to the header width and elided every mask.
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    dialog.show();
    QCoreApplication::processEvents();
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    const QFontMetrics fm(tree->font());
    int widest = 0;
    for (QTreeWidgetItemIterator it(tree); *it != nullptr; ++it) {
        widest = qMax(widest, fm.horizontalAdvance((*it)->text(1)));
    }
    QVERIFY(widest > 0);
    QVERIFY2(tree->columnWidth(1) >= widest,
             qPrintable(QStringLiteral("mask column %1 px, widest mask %2 px")
                            .arg(tree->columnWidth(1))
                            .arg(widest)));
}

void TestMaskLibraryDialog::builderLayoutFitsWithoutHorizontalScrollbar()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    dialog.show();
    QCoreApplication::processEvents();
    auto *tabs = dialog.findChild<QTabWidget *>();
    QVERIFY(tabs != nullptr);
    auto *builder = dialog.findChild<QWidget *>(QStringLiteral("tab_builder"));
    QVERIFY(builder != nullptr);
    tabs->setCurrentWidget(builder);
    QCoreApplication::processEvents();

    auto *scroll = child<QScrollArea>(dialog, "scrollArea_builder");
    QCOMPARE(scroll->horizontalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
    QVERIFY(!scroll->horizontalScrollBar()->isVisible());
    // Side by side with the Increment box the edits were 43 px wide.
    QVERIFY(child<QLineEdit>(dialog, "lineEdit_builder_charset1")->width() > 120);
    QVERIFY(child<QLineEdit>(dialog, "lineEdit_builder_charset8")->width() > 120);
}

void TestMaskLibraryDialog::templateDetailsSitBelowTheTree()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    dialog.show();
    QCoreApplication::processEvents();

    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    auto *details = dialog.findChild<QGroupBox *>(QStringLiteral("groupBox_template_details"));
    if (details == nullptr) {
        QFAIL("the template details box is missing");
    }
    QVERIFY(details->geometry().top() >= tree->geometry().bottom() - 1);
    QVERIFY(details->width() > tree->width() * 3 / 4);
}

void TestMaskLibraryDialog::templateDetailsKeepTheirHeight()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    dialog.show();
    QCoreApplication::processEvents();

    auto *details = dialog.findChild<QGroupBox *>(QStringLiteral("groupBox_template_details"));
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    QVERIFY(details != nullptr);
    const QSize detailsSize = details->size();
    const int treeHeight = tree->height();
    for (const char *name :
         {"4-digit PIN", "Incrementing PIN", "Vowels and digits", "Mine", "8 lowercase letters"}) {
        QVERIFY2(templateItem(dialog, QString::fromLatin1(name)) != nullptr, name);
        QCoreApplication::processEvents();
        QCOMPARE(details->size(), detailsSize);
        QCOMPARE(tree->height(), treeHeight);
    }
}

void TestMaskLibraryDialog::emptyTemplateDescriptionIsHidden()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    auto *description = child<QLabel>(dialog, "label_template_description");

    QVERIFY(templateItem(dialog, QStringLiteral("4-digit PIN")) != nullptr);
    QVERIFY(!description->isHidden());
    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    QVERIFY(description->isHidden());

    // A category has no template, so the hint is shown again.
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    QTreeWidgetItem *category = tree->topLevelItem(0);
    QVERIFY(category != nullptr);
    tree->setCurrentItem(category);
    QVERIFY(!description->isHidden());
}

void TestMaskLibraryDialog::guideLinkShowsItsTargetAsTooltip()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    auto *guide = dialog.findChild<QTextBrowser *>(QStringLiteral("textBrowser_guide"));
    QVERIFY(guide != nullptr);

    QString href;
    QString tooltip;
    for (QTextBlock block = guide->document()->begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            if (!fragment.isValid()) {
                continue;
            }
            const QTextCharFormat format = fragment.charFormat();
            if (format.isAnchor()) {
                href = format.anchorHref();
                tooltip = format.toolTip();
            }
        }
    }
    QCOMPARE(href, QString(AppConstants::Urls::HashcatMaskAttack));
    QCOMPARE(tooltip, href);
}

void TestMaskLibraryDialog::builderPositionsListShowsSeveralEntries()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    dialog.show();
    QCoreApplication::processEvents();
    auto *tabs = dialog.findChild<QTabWidget *>();
    QVERIFY(tabs != nullptr);
    auto *builder = dialog.findChild<QWidget *>(QStringLiteral("tab_builder"));
    QVERIFY(builder != nullptr);
    tabs->setCurrentWidget(builder);
    QCoreApplication::processEvents();

    auto *list = child<QListWidget>(dialog, "listWidget_builder_positions");
    // At least six rows visible at the default dialog size (was ~3).
    QVERIFY(list->viewport()->height() >= 6 * QFontMetrics(list->font()).height());
}

void TestMaskLibraryDialog::builderStatusAreaKeepsItsHeight()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    dialog.show();
    QCoreApplication::processEvents();
    auto *tabs = dialog.findChild<QTabWidget *>();
    QVERIFY(tabs != nullptr);
    tabs->setCurrentWidget(dialog.findChild<QWidget *>(QStringLiteral("tab_builder")));
    QCoreApplication::processEvents();

    auto *scroll = child<QScrollArea>(dialog, "scrollArea_builder");
    const int before = scroll->viewport()->height();

    auto *token = child<QComboBox>(dialog, "comboBox_builder_token");
    token->setCurrentIndex(token->findData(QStringLiteral("?1")));
    child<QPushButton>(dialog, "pushButton_builder_add")->click();
    QCoreApplication::processEvents();

    QVERIFY(!child<QLabel>(dialog, "label_builder_validation")->text().isEmpty());
    QCOMPARE(scroll->viewport()->height(), before);
}

void TestMaskLibraryDialog::builderStatusAreaScrollsLongNotices()
{
    const QString longName(240, QLatin1Char('N'));
    const auto store = makeStore({userEntry(longName, QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    dialog.resize(620, 600);
    dialog.show();
    QCoreApplication::processEvents();

    auto *tabs = dialog.findChild<QTabWidget *>();
    QVERIFY(tabs != nullptr);
    auto *builder = dialog.findChild<QWidget *>(QStringLiteral("tab_builder"));
    QVERIFY(builder != nullptr);
    tabs->setCurrentWidget(builder);
    QCoreApplication::processEvents();

    auto *scroll = child<QScrollArea>(dialog, "scrollArea_builder");
    auto *status = child<QScrollArea>(dialog, "scrollArea_builder_status");
    const int before = scroll->viewport()->height();
    const int statusHeight = status->height();

    tabs->setCurrentIndex(0);
    QVERIFY(templateItem(dialog, longName) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    QCoreApplication::processEvents();

    QVERIFY(!child<QLabel>(dialog, "label_builder_editing")->isHidden());
    QCOMPARE(scroll->viewport()->height(), before);
    QCOMPARE(status->height(), statusHeight);
    QVERIFY(status->verticalScrollBar()->isVisible());
}

void TestMaskLibraryDialog::templateButtonsFitInANarrowDialog()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    dialog.resize(620, 600);
    dialog.show();
    QCoreApplication::processEvents();

    for (const char *name : {"pushButton_apply_template", "pushButton_rename_template",
                             "pushButton_delete_template", "pushButton_edit_template",
                             "pushButton_import_mask_library", "pushButton_export_mask_library"}) {
        QVERIFY2(child<QPushButton>(dialog, name)->geometry().right() <= dialog.width(), name);
    }
}

void TestMaskLibraryDialog::helpTabsScrollInsideASmallDialog()
{
    MaskLibraryDialog dialog(AttackMode::Straight, false, seed());
    dialog.resize(620, 560);
    dialog.show();
    QCoreApplication::processEvents();

    QVERIFY(dialog.findChild<QTextBrowser *>(QStringLiteral("textBrowser_reference")) != nullptr);
    auto *guide = dialog.findChild<QTextBrowser *>(QStringLiteral("textBrowser_guide"));
    QVERIFY(guide != nullptr);
    auto *guideScroll = dialog.findChild<QScrollArea *>(QStringLiteral("scrollArea_guide"));
    QVERIFY(guideScroll != nullptr);
    auto *tabs = dialog.findChild<QTabWidget *>();
    QVERIFY(tabs != nullptr);
    tabs->setCurrentWidget(dialog.findChild<QWidget *>(QStringLiteral("tab_guide")));
    QCoreApplication::processEvents();
    QTRY_VERIFY(guideScroll->verticalScrollBar()->isVisible());
}

void TestMaskLibraryDialog::templateAndBuilderShowCommandPreview()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    auto *templateCommand = child<QLineEdit>(dialog, "lineEdit_template_command");
    auto *builderCommand = child<QLineEdit>(dialog, "lineEdit_builder_command");
    QVERIFY(templateCommand->isReadOnly());
    QVERIFY(builderCommand->isReadOnly());

    QVERIFY(templateItem(dialog, QStringLiteral("4-digit PIN")) != nullptr);
    QVERIFY(!templateCommand->isHidden());
    QVERIFY(templateCommand->text().contains(QStringLiteral("--attack-mode 3")));
    QVERIFY(templateCommand->text().contains(QStringLiteral("?d?d?d?d")));

    QVERIFY(templateItem(dialog, QStringLiteral("Incrementing PIN")) != nullptr);
    QVERIFY(templateCommand->text().contains(QStringLiteral("--increment-min 4")));
    QVERIFY(templateCommand->text().contains(QStringLiteral("--increment-max 8")));

    QVERIFY(templateItem(dialog, QStringLiteral("Vowels and digits")) != nullptr);
    QVERIFY(templateCommand->text().contains(QStringLiteral("--custom-charset1")));
    QVERIFY(templateCommand->text().contains(QStringLiteral("aeiou?d")));

    // The builder preview follows its live state.
    addToken(dialog, QStringLiteral("?d"));
    QVERIFY(builderCommand->text().contains(QStringLiteral("--attack-mode 3")));
    QVERIFY(builderCommand->text().contains(QStringLiteral("?d")));
    child<QLineEdit>(dialog, "lineEdit_builder_charset1")->setText(QStringLiteral("abc"));
    addToken(dialog, QStringLiteral("?1"));
    QVERIFY(builderCommand->text().contains(QStringLiteral("--custom-charset1")));
    QVERIFY(builderCommand->text().contains(QStringLiteral("abc")));
    child<QCheckBox>(dialog, "checkBox_builder_increment")->setChecked(true);
    child<QSpinBox>(dialog, "spinBox_builder_increment_min")->setValue(1);
    child<QSpinBox>(dialog, "spinBox_builder_increment_max")->setValue(2);
    QVERIFY(builderCommand->text().contains(QStringLiteral("--increment")));
    QVERIFY(builderCommand->text().contains(QStringLiteral("--increment-min 1")));
    QVERIFY(builderCommand->text().contains(QStringLiteral("--increment-max 2")));

    // A supplied provider replaces the standalone fallback.
    MaskLibraryDialog custom(AttackMode::BruteForce, false, seed(QStringLiteral("?d?l")), nullptr,
                             nullptr, QString(), [](const MaskLibrary::Preset &preset) {
                                 return QStringLiteral("custom %1").arg(preset.mask);
                             });
    QVERIFY(templateItem(custom, QStringLiteral("4-digit PIN")) != nullptr);
    QCOMPARE(child<QLineEdit>(custom, "lineEdit_template_command")->text(),
             QStringLiteral("custom ?d?d?d?d"));
}

void TestMaskLibraryDialog::templateDoubleClickOpensTheBuilder()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    auto *tree = child<QTreeWidget>(dialog, "treeWidget_templates");
    const QList<QTreeWidgetItem *> items =
        tree->findItems(QStringLiteral("4-digit PIN"), Qt::MatchExactly | Qt::MatchRecursive);
    QCOMPARE(items.size(), 1);
    emit tree->itemDoubleClicked(items.first(), 0);
    auto *tabs = dialog.findChild<QTabWidget *>();
    QCOMPARE(tabs->currentWidget()->objectName(), QStringLiteral("tab_builder"));
    QCOMPARE(child<QListWidget>(dialog, "listWidget_builder_positions")->count(), 4);
    QVERIFY(child<QLabel>(dialog, "label_builder_editing")->isHidden());
}

void TestMaskLibraryDialog::builderMovesPositionsAndCountsMaskPositions()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(QStringLiteral("Pass?d")));
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    QCOMPARE(positions->count(), 5);
    auto *positionCount = child<QLabel>(dialog, "label_builder_position_count");
    QVERIFY(positionCount->text().contains(QStringLiteral("5")));
    auto *mask = child<QLineEdit>(dialog, "lineEdit_builder_mask");
    auto *moveUp = child<QPushButton>(dialog, "pushButton_builder_move_up");
    auto *moveDown = child<QPushButton>(dialog, "pushButton_builder_move_down");

    positions->setCurrentRow(0);
    QVERIFY(!moveUp->isEnabled());
    QVERIFY(moveDown->isEnabled());
    positions->setCurrentRow(4);
    QVERIFY(moveUp->isEnabled());
    QVERIFY(!moveDown->isEnabled());

    moveUp->click();
    QCOMPARE(positions->currentRow(), 3);
    QCOMPARE(mask->text(), QStringLiteral("Pas?ds"));
    QVERIFY(moveDown->isEnabled());
    moveDown->click();
    QCOMPARE(mask->text(), QStringLiteral("Pass?d"));
}

void TestMaskLibraryDialog::builderCountsHexLiteralsAsBytePairs()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, true, seed(QStringLiteral("abcd?d")));
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("abcd?d"));
    QVERIFY(child<QLabel>(dialog, "label_builder_position_count")
                ->text()
                .contains(QStringLiteral("3")));

    // An odd hex literal has no position count; validation reports the error.
    MaskLibraryDialog odd(AttackMode::BruteForce, true, seed(QStringLiteral("abc")));
    QVERIFY(
        child<QLabel>(odd, "label_builder_position_count")->text().contains(QStringLiteral("0")));
    QVERIFY(!child<QLabel>(odd, "label_builder_validation")->text().isEmpty());
}

void TestMaskLibraryDialog::builderIncrementControlsExplainThemselves()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(QStringLiteral("?d?d")));
    for (const char *name :
         {"checkBox_builder_increment", "spinBox_builder_increment_min",
          "spinBox_builder_increment_max", "checkBox_builder_increment_inverse"}) {
        QVERIFY2(!child<QWidget>(dialog, name)->toolTip().isEmpty(), name);
    }
    QVERIFY(child<QWidget>(dialog, "spinBox_builder_increment_min")
                ->toolTip()
                .contains(QStringLiteral("0")));
    QVERIFY(child<QWidget>(dialog, "spinBox_builder_increment_max")
                ->toolTip()
                .contains(QStringLiteral("0")));
    QVERIFY(child<QWidget>(dialog, "checkBox_builder_increment_inverse")
                ->toolTip()
                .contains(QStringLiteral("-ii")));

    child<QCheckBox>(dialog, "checkBox_builder_increment")->setChecked(true);
    child<QSpinBox>(dialog, "spinBox_builder_increment_min")->setValue(1);
    child<QSpinBox>(dialog, "spinBox_builder_increment_max")->setValue(2);
    child<QCheckBox>(dialog, "checkBox_builder_increment_inverse")->setChecked(true);
    const QString command = child<QLineEdit>(dialog, "lineEdit_builder_command")->text();
    QVERIFY(command.contains(QStringLiteral("--increment-min 1")));
    QVERIFY(command.contains(QStringLiteral("--increment-max 2")));
    QVERIFY(command.contains(QStringLiteral("--increment-inverse")));

    auto *reset = child<QPushButton>(dialog, "pushButton_builder_reset");
    QVERIFY(reset->text().contains(QStringLiteral("Rese")));
    QVERIFY(!reset->toolTip().isEmpty());
}

void TestMaskLibraryDialog::filePickerStartsInTheFieldFolderOrFallsBack()
{
    const QString hashcatDir =
        TestEnvironment::scratchDir().filePath(QStringLiteral("picker-hashcat"));
    QVERIFY(QDir().mkpath(hashcatDir));
    const QString program = QDir(hashcatDir).filePath(QStringLiteral("hashcat"));
    QVERIFY(TestEnvironment::writeFile(program, QByteArrayLiteral("x")));
    const QString maskDir = TestEnvironment::scratchDir().filePath(QStringLiteral("picker-masks"));
    QVERIFY(QDir().mkpath(maskDir));
    const QString maskFile = QDir(maskDir).filePath(QStringLiteral("test.hcmask"));
    QVERIFY(TestEnvironment::writeFile(maskFile, QByteArrayLiteral("?d\n")));

    QCOMPARE(suggestedStartFolder(maskFile, QString()), QDir::cleanPath(maskDir));

    // Relative field paths resolve against the hashcat directory, but a bare
    // name or an inline charset is not a path and falls back to Documents.
    const QString relativeDir = QDir(hashcatDir).filePath(QStringLiteral("masks"));
    QVERIFY(QDir().mkpath(relativeDir));
    QCOMPARE(suggestedStartFolder(QStringLiteral("masks/test.hcmask"), program),
             QDir::cleanPath(relativeDir));
    QCOMPARE(suggestedStartFolder(QStringLiteral("test.hcmask"), program), suggestedFolder());
    QCOMPARE(suggestedStartFolder(QStringLiteral("abc"), program), suggestedFolder());
    QCOMPARE(suggestedStartFolder(QString(), program), suggestedFolder());

    const QString missing =
        TestEnvironment::scratchDir().filePath(QStringLiteral("does-not-exist/test.hcmask"));
    QCOMPARE(suggestedStartFolder(missing, program), suggestedFolder());
    QVERIFY(QFileInfo(suggestedFolder()).isDir());
}

void TestMaskLibraryDialog::closeConfirmsDescriptionOnlyEdits()
{
    const auto store = makeStore({userEntry(QStringLiteral("Mine"), QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    dialog.show();
    QCoreApplication::processEvents();
    QVERIFY(templateItem(dialog, QStringLiteral("Mine")) != nullptr);
    child<QPushButton>(dialog, "pushButton_edit_template")->click();
    child<QLineEdit>(dialog, "lineEdit_builder_description")->setText(QStringLiteral("Changed"));

    QSignalSpy rejected(&dialog, &QDialog::rejected);
    {
        ModalDriver driver;
        driver.acceptConfirmation = false;
        driver.start();
        static_cast<QDialog *>(&dialog)->reject();
        driver.stop();
        QCOMPARE(rejected.count(), 0);
        QVERIFY(!driver.messages.isEmpty());
    }
    {
        ModalDriver driver;
        driver.acceptConfirmation = true;
        driver.start();
        dialog.close();
        driver.stop();
        // closeEvent confirms once; QDialog's internal reject must not ask again.
        QCOMPARE(driver.messages.size(), 1);
        QCOMPARE(rejected.count(), 1);
    }
}

void TestMaskLibraryDialog::standalonePreviewReflectsHexMode()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, true, seed(QStringLiteral("?d?d")));
    QVERIFY(templateItem(dialog, QStringLiteral("4-digit PIN")) != nullptr);
    QVERIFY(child<QLineEdit>(dialog, "lineEdit_template_command")
                ->text()
                .contains(QStringLiteral("--hex-charset")));
    addToken(dialog, QStringLiteral("?d"));
    QVERIFY(child<QLineEdit>(dialog, "lineEdit_builder_command")
                ->text()
                .contains(QStringLiteral("--hex-charset")));
}

void TestMaskLibraryDialog::elidedTemplateNameHasTooltipAndAccessibleText()
{
    const QString longName = QStringLiteral("N").repeated(160);
    const auto store = makeStore({userEntry(longName, QStringLiteral("?d"))});
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(), store.get());
    QTreeWidgetItem *item = templateItem(dialog, longName);
    QVERIFY(item != nullptr);
    QCOMPARE(item->toolTip(0), longName);
    QCOMPARE(item->data(0, Qt::AccessibleTextRole).toString(), longName);
}

void TestMaskLibraryDialog::deleteKeyRemovesSelectedBuilderPosition()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed(QStringLiteral("?d?l")));
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    QCOMPARE(positions->count(), 2);
    positions->setCurrentRow(0);
    QTest::keyClick(positions, Qt::Key_Delete);
    QCOMPARE(positions->count(), 1);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("?l"));
    positions->setCurrentRow(0);
    QTest::keyClick(positions, Qt::Key_Backspace);
    QCOMPARE(positions->count(), 0);
    QVERIFY(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text().isEmpty());
}

void TestMaskLibraryDialog::enterInTokenComboAddsSelectedToken()
{
    MaskLibraryDialog dialog(AttackMode::BruteForce, false, seed());
    auto *combo = child<QComboBox>(dialog, "comboBox_builder_token");
    combo->setCurrentIndex(combo->findData(QStringLiteral("?d")));
    QTest::keyClick(combo, Qt::Key_Return);
    auto *positions = child<QListWidget>(dialog, "listWidget_builder_positions");
    QCOMPARE(positions->count(), 1);
    QCOMPARE(child<QLineEdit>(dialog, "lineEdit_builder_mask")->text(), QStringLiteral("?d"));

    // Concise labels keep the combo narrow; tooltips carry the full set description.
    const int special = combo->findData(QStringLiteral("?s"));
    QVERIFY(special >= 0);
    QVERIFY(combo->itemText(special) != QLatin1String("?s  !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"));
    QVERIFY(
        combo->itemData(special, Qt::ToolTipRole).toString().contains(QStringLiteral("special")));
    const int all = combo->findData(QStringLiteral("?a"));
    QVERIFY(all >= 0);
    QVERIFY(combo->itemData(all, Qt::ToolTipRole).toString().contains(QStringLiteral("?l?u?d?s")));
}

int main(int argc, char *argv[])
{
    TestMaskLibraryDialog test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/true);
}

#include "tst_masklibrarydialog.moc"
