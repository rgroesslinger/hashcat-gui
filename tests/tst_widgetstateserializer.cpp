/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "testenvironment.h"
#include "widgetstateserializer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QLineEdit>
#include <QListWidget>
#include <QRadioButton>
#include <QSpinBox>

// What the mapping between a form and its values does: every widget type the
// serializer knows, the fields the caller asked to keep out, and the names of
// the values that no widget claimed.
class TestWidgetStateSerializer : public QObject
{
    Q_OBJECT

private slots:
    void roundTrip();
    void comboBoxIdentifiersSurviveAShiftedList();
    void comboBoxWithoutDataIsStoredByItsIndex();
    void comboBoxIdentifierIsNotMatchedByText();
    void anUnknownIdentifierChangesNothing();
    void nonAsciiValuesSurviveTheValues();
    void ignoredWidgetsAreNotSaved();
    void ignoredWidgetsAreNotRestored();
    void theEditorsOfTheSpinBoxesAreNotSaved();
    void theEditorsOfTheSpinBoxesAreNotRestored();
    void aValueNoWidgetClaimedIsReported();
    void aValueOfTheWrongTypeIsNotApplied();
    void aFractionalNumberIsNotAppliedToASpinBox();
    void outOfRangeNumbersAreReportedAsClamped();
    void aListWithAMalformedEntryIsNotApplied();
    void aListWithMalformedFieldsIsNotApplied();
    void theInputIsNotModified();
};

namespace
{

// One of every widget type the serializer understands, under object names a
// real session would carry.
struct Form {
    Form()
        : lineEdit(new QLineEdit(&widget)), checkBox(new QCheckBox(&widget)),
          comboBox(new QComboBox(&widget)), comboBoxWithData(new QComboBox(&widget)),
          radioButton(new QRadioButton(&widget)), spinBox(new QSpinBox(&widget)),
          doubleSpinBox(new QDoubleSpinBox(&widget)), listWidget(new QListWidget(&widget))
    {
        lineEdit->setObjectName(QStringLiteral("lineEdit_command"));

        checkBox->setObjectName(QStringLiteral("checkBox_rules"));

        comboBox->setObjectName(QStringLiteral("comboBox_language"));
        comboBox->addItems(
            {QStringLiteral("English"), QStringLiteral("Deutsch"), QStringLiteral("Srpski")});

        // A combo box whose entries carry an id, the way the attack modes
        // and the hash types do.
        comboBoxWithData->setObjectName(QStringLiteral("comboBox_hash_type"));
        comboBoxWithData->addItem(QStringLiteral("MD5"), 0U);
        comboBoxWithData->addItem(QStringLiteral("NTLM"), 1000U);

        radioButton->setObjectName(QStringLiteral("radioButton_plain"));

        spinBox->setObjectName(QStringLiteral("spinBox_runtime"));

        doubleSpinBox->setObjectName(QStringLiteral("doubleSpinBox_ratio"));

        listWidget->setObjectName(QStringLiteral("listWidget_wordlist"));

        widgets = collectStateWidgets(&widget);
    }

    QWidget widget;
    QLineEdit *lineEdit;
    QCheckBox *checkBox;
    QComboBox *comboBox;
    QComboBox *comboBoxWithData;
    QRadioButton *radioButton;
    QSpinBox *spinBox;
    QDoubleSpinBox *doubleSpinBox;
    QListWidget *listWidget;
    StateWidgetLists widgets;
};

// Values no freshly built form holds, so a load that changes nothing is
// caught by every single comparison below.
void fill(Form &form)
{
    form.lineEdit->setText(QStringLiteral("-m 0 --quiet"));
    form.checkBox->setChecked(true);
    form.comboBox->setCurrentIndex(2);
    form.comboBoxWithData->setCurrentIndex(1);
    form.radioButton->setChecked(true);
    form.spinBox->setValue(42);
    form.doubleSpinBox->setValue(2.5);

    auto *rockyou = new QListWidgetItem(QStringLiteral("rockyou.txt"), form.listWidget);
    rockyou->setCheckState(Qt::Checked);
    auto *best64 = new QListWidgetItem(QStringLiteral("best64.rule"), form.listWidget);
    best64->setCheckState(Qt::Unchecked);
}

} // namespace

// Save one form, restore it into a second one, and find every value where
// it was - text, flags, indices, numbers and the list with its check states.
void TestWidgetStateSerializer::roundTrip()
{
    Form source;
    fill(source);

    const QJsonObject values = WidgetStateSerializer::toJson(source.widgets);

    Form restored;
    WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(restored.lineEdit->text(), QStringLiteral("-m 0 --quiet"));
    QCOMPARE(restored.checkBox->isChecked(), true);
    QCOMPARE(restored.comboBox->currentIndex(), 2);
    QCOMPARE(restored.comboBoxWithData->currentIndex(), 1);
    QCOMPARE(restored.comboBoxWithData->currentData().toUInt(), 1000U);
    QCOMPARE(restored.radioButton->isChecked(), true);
    QCOMPARE(restored.spinBox->value(), 42);
    QCOMPARE(restored.doubleSpinBox->value(), 2.5);
    QCOMPARE(restored.listWidget->count(), 2);
    QCOMPARE(restored.listWidget->item(0)->text(), QStringLiteral("rockyou.txt"));
    QCOMPARE(restored.listWidget->item(0)->checkState(), Qt::Checked);
    QCOMPARE(restored.listWidget->item(1)->text(), QStringLiteral("best64.rule"));
    QCOMPARE(restored.listWidget->item(1)->checkState(), Qt::Unchecked);
}

// A combo box is stored by the identifier of its selected entry. A list
// that grew in the middle must not change what a session selects.
void TestWidgetStateSerializer::comboBoxIdentifiersSurviveAShiftedList()
{
    Form source;
    source.comboBoxWithData->setCurrentIndex(1); // NTLM, id 1000

    // The values hold the id, not the position...
    const QJsonObject values = WidgetStateSerializer::toJson(source.widgets);
    QCOMPARE(values.value(QStringLiteral("comboBox_hash_type")).toInt(), 1000);

    // ... and a list that has grown in front of it still selects the same
    // entry.
    Form restored;
    restored.comboBoxWithData->clear();
    restored.comboBoxWithData->addItem(QStringLiteral("SHA-1"), 100U);
    restored.comboBoxWithData->addItem(QStringLiteral("MD5"), 0U);
    restored.comboBoxWithData->addItem(QStringLiteral("NTLM"), 1000U);

    WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(restored.comboBoxWithData->currentIndex(), 2);
    QCOMPARE(restored.comboBoxWithData->currentData().toUInt(), 1000U);
}

// A combo box whose entries carry no identifier falls back to its position.
void TestWidgetStateSerializer::comboBoxWithoutDataIsStoredByItsIndex()
{
    Form source;
    source.comboBox->setCurrentIndex(1); // "Deutsch"

    const QJsonObject values = WidgetStateSerializer::toJson(source.widgets);
    QCOMPARE(values.value(QStringLiteral("comboBox_language")).toInt(), 1);

    Form restored;
    WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(restored.comboBox->currentIndex(), 1);
    QCOMPARE(restored.comboBox->currentText(), QStringLiteral("Deutsch"));
}

// A stored identifier is looked up in the item data only; a display text that
// happens to match it must not select an entry the session never named.
void TestWidgetStateSerializer::comboBoxIdentifierIsNotMatchedByText()
{
    QJsonObject values;
    values.insert(QStringLiteral("comboBox_hash_type"), 1);

    Form restored;
    restored.comboBoxWithData->clear();
    // The text "1" is not the identifier 1; only the data counts.
    restored.comboBoxWithData->addItem(QStringLiteral("1"), 5U);
    restored.comboBoxWithData->addItem(QStringLiteral("MD5"), 0U);
    restored.comboBoxWithData->setCurrentIndex(1); // MD5, id 0

    WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    // The identifier 1 is unknown, so nothing changes - even though an entry
    // displays "1".
    QCOMPARE(restored.comboBoxWithData->currentIndex(), 1);
    QCOMPARE(restored.comboBoxWithData->currentData().toUInt(), 0U);
}

// An identifier the list does not know leaves the combo box alone. The
// position would point at a different entry, and silently selecting that is
// exactly what the identifier exists to prevent.
void TestWidgetStateSerializer::anUnknownIdentifierChangesNothing()
{
    QJsonObject values;
    values.insert(QStringLiteral("comboBox_hash_type"), 9999);

    Form restored;
    restored.comboBoxWithData->setCurrentIndex(1); // NTLM

    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(result.unknownComboIds, QStringList{QStringLiteral("comboBox_hash_type")});
    QCOMPARE(restored.comboBoxWithData->currentIndex(), 1);
    QCOMPARE(restored.comboBoxWithData->currentData().toUInt(), 1000U);
}

// A field may hold non-ASCII text, and it has to survive the round trip
// unchanged.
void TestWidgetStateSerializer::nonAsciiValuesSurviveTheValues()
{
    const QString text = QStringLiteral("W\u00f6rterbuch \u2013 \u00e4\u00f6\u00fc\u00df");
    const QString entry = QStringLiteral("\u65e5\u672c\u8a9e.txt"); // 日本語.txt

    Form source;
    source.lineEdit->setText(text);
    auto *item = new QListWidgetItem(entry, source.listWidget);
    item->setCheckState(Qt::Checked);

    const QJsonObject values = WidgetStateSerializer::toJson(source.widgets);

    Form restored;
    WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(restored.lineEdit->text(), text);
    QCOMPARE(restored.listWidget->count(), 1);
    QCOMPARE(restored.listWidget->item(0)->text(), entry);
    QCOMPARE(restored.listWidget->item(0)->checkState(), Qt::Checked);
}

// The caller named lineEdit_command; its key and its value must not reach
// the values, while the rest of the form does.
void TestWidgetStateSerializer::ignoredWidgetsAreNotSaved()
{
    Form source;
    fill(source);

    const QJsonObject values =
        WidgetStateSerializer::toJson(source.widgets, {QStringLiteral("lineEdit_command")});

    QVERIFY(!values.contains(QStringLiteral("lineEdit_command")));
    QVERIFY(!values.contains(QStringLiteral("-m 0 --quiet")));
    QVERIFY(values.contains(QStringLiteral("spinBox_runtime")));
}

// The values do hold the value; the loader was told to leave lineEdit_command
// alone, so the target keeps its own text while everything else restores.
void TestWidgetStateSerializer::ignoredWidgetsAreNotRestored()
{
    Form source;
    fill(source);

    const QJsonObject values = WidgetStateSerializer::toJson(source.widgets);

    Form target;
    target.lineEdit->setText(QStringLiteral("keep me"));
    WidgetStateSerializer::applyToWidgets(values, target.widgets,
                                          {QStringLiteral("lineEdit_command")});

    QCOMPARE(target.lineEdit->text(), QStringLiteral("keep me"));
    // ... and the widgets not on the list still restored
    QVERIFY(target.checkBox->isChecked());
    QCOMPARE(target.spinBox->value(), 42);
}

// The editor a spin box builds for itself is a child of that spin box, and
// the name Qt gives it is the same for every spin box. It belongs to no
// field of the form, so the session must not carry it.
void TestWidgetStateSerializer::theEditorsOfTheSpinBoxesAreNotSaved()
{
    Form source;
    fill(source);

    const QJsonObject values = WidgetStateSerializer::toJson(source.widgets);

    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        QVERIFY2(
            !it.key().startsWith(QStringLiteral("qt_")),
            qPrintable(QStringLiteral("the session holds the internal name %1").arg(it.key())));
        QVERIFY2(!it.key().isEmpty(), "the session holds a value without a name");
    }
}

// A file that names the editor of a spin box is a file of another version or
// one that was edited by hand. The name is reported, and no spin box changes:
// the value must not reach a field through the editor.
void TestWidgetStateSerializer::theEditorsOfTheSpinBoxesAreNotRestored()
{
    QJsonObject values;
    values.insert(QStringLiteral("qt_spinbox_lineedit"), QStringLiteral("999"));

    Form restored;
    restored.spinBox->setValue(42);
    restored.doubleSpinBox->setValue(2.5);

    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(result.unknownKeys, QStringList{QStringLiteral("qt_spinbox_lineedit")});
    QVERIFY(result.wrongTypes.isEmpty());
    QCOMPARE(restored.spinBox->value(), 42);
    QCOMPARE(restored.doubleSpinBox->value(), 2.5);
}

// A value that names no widget is the one of a file that was made by another
// version, or that was edited by hand. The caller has to be able to name it.
void TestWidgetStateSerializer::aValueNoWidgetClaimedIsReported()
{
    QJsonObject values;
    values.insert(QStringLiteral("lineEdit_command"), QStringLiteral("-m 0 --quiet"));
    values.insert(QStringLiteral("lineEdit_fromTheFuture"), QStringLiteral("something"));

    Form restored;
    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(result.unknownKeys, QStringList{QStringLiteral("lineEdit_fromTheFuture")});
    QVERIFY(result.wrongTypes.isEmpty());
    QCOMPARE(restored.lineEdit->text(), QStringLiteral("-m 0 --quiet"));
}

// A value of the wrong type cannot be applied: converting it would change
// something the user did not ask for. The widget keeps what it has, and the
// value is reported.
void TestWidgetStateSerializer::aValueOfTheWrongTypeIsNotApplied()
{
    QJsonObject values;
    // A check box wants a boolean, a spin box a number, a line edit a text.
    values.insert(QStringLiteral("checkBox_rules"), QStringLiteral("invalidString"));
    values.insert(QStringLiteral("spinBox_runtime"), QStringLiteral("64"));
    values.insert(QStringLiteral("lineEdit_command"), 42);

    Form restored;
    restored.checkBox->setChecked(true);
    restored.spinBox->setValue(32);
    restored.lineEdit->setText(QStringLiteral("keep me"));

    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    // The widgets are walked by type, so the names come in that order.
    QCOMPARE(result.wrongTypes,
             QStringList({QStringLiteral("lineEdit_command"), QStringLiteral("checkBox_rules"),
                          QStringLiteral("spinBox_runtime")}));
    QVERIFY(result.unknownKeys.isEmpty());

    // The widgets keep the values they had.
    QCOMPARE(restored.checkBox->isChecked(), true);
    QCOMPARE(restored.spinBox->value(), 32);
    QCOMPARE(restored.lineEdit->text(), QStringLiteral("keep me"));
}

// A spin box takes whole numbers. A value with a fraction is of the wrong
// type: it is named and not applied, instead of reaching the widget as the
// zero that QJsonValue::toInt() answers with.
void TestWidgetStateSerializer::aFractionalNumberIsNotAppliedToASpinBox()
{
    QJsonObject values;
    values.insert(QStringLiteral("spinBox_runtime"), 3.5);

    Form restored;
    restored.spinBox->setValue(32);

    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(result.wrongTypes, QStringList{QStringLiteral("spinBox_runtime")});
    QVERIFY(result.unknownKeys.isEmpty());
    QCOMPARE(restored.spinBox->value(), 32);
}

// An out-of-range number is applied as the widget's bound, but the caller has
// to be able to say that the file's value was not the value shown.
void TestWidgetStateSerializer::outOfRangeNumbersAreReportedAsClamped()
{
    QJsonObject values;
    values.insert(QStringLiteral("spinBox_runtime"), 1000);
    values.insert(QStringLiteral("doubleSpinBox_ratio"), -5.5);

    Form restored;
    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(result.clampedValues, QStringList({QStringLiteral("spinBox_runtime"),
                                                QStringLiteral("doubleSpinBox_ratio")}));
    QCOMPARE(restored.spinBox->value(), restored.spinBox->maximum());
    QCOMPARE(restored.doubleSpinBox->value(), restored.doubleSpinBox->minimum());
}

// The entries of a list have to be the objects the exporter wrote. A list
// with an entry that is not one is named and not applied: the list of the
// user stays as it is.
void TestWidgetStateSerializer::aListWithAMalformedEntryIsNotApplied()
{
    QJsonObject values;
    QJsonArray list;
    list.append(QJsonObject{{QStringLiteral("text"), QStringLiteral("rockyou.txt")},
                            {QStringLiteral("checked"), true}});
    list.append(QStringLiteral("not an object"));
    values.insert(QStringLiteral("listWidget_wordlist"), list);

    Form restored;
    auto *kept = new QListWidgetItem(QStringLiteral("best64.rule"), restored.listWidget);
    kept->setCheckState(Qt::Checked);

    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(result.wrongTypes, QStringList{QStringLiteral("listWidget_wordlist")});
    QVERIFY(result.unknownKeys.isEmpty());
    QCOMPARE(restored.listWidget->count(), 1);
    QCOMPARE(restored.listWidget->item(0)->text(), QStringLiteral("best64.rule"));
}

// An object with the right shape but wrong field types would silently become
// a blank unchecked row; refuse the whole list with a note instead.
void TestWidgetStateSerializer::aListWithMalformedFieldsIsNotApplied()
{
    QJsonObject values;
    QJsonArray list;
    list.append(QJsonObject{{QStringLiteral("text"), 42}});
    values.insert(QStringLiteral("listWidget_wordlist"), list);

    Form restored;
    auto *kept = new QListWidgetItem(QStringLiteral("best64.rule"), restored.listWidget);
    kept->setCheckState(Qt::Checked);

    const WidgetStateSerializer::ApplyResult result =
        WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(result.wrongTypes, QStringList{QStringLiteral("listWidget_wordlist")});
    QCOMPARE(restored.listWidget->count(), 1);
    QCOMPARE(restored.listWidget->item(0)->text(), QStringLiteral("best64.rule"));
}

// The caller reads the values after they were applied - the hash type, for
// one - so the mapping must not touch what it was given.
void TestWidgetStateSerializer::theInputIsNotModified()
{
    Form source;
    fill(source);

    const QJsonObject values = WidgetStateSerializer::toJson(source.widgets);

    Form restored;
    WidgetStateSerializer::applyToWidgets(values, restored.widgets);

    QCOMPARE(values.value(QStringLiteral("comboBox_hash_type")).toInt(), 1000);
    QCOMPARE(values.value(QStringLiteral("lineEdit_command")).toString(),
             QStringLiteral("-m 0 --quiet"));
}

int main(int argc, char *argv[])
{
    TestWidgetStateSerializer test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/true);
}

#include "tst_widgetstateserializer.moc"
