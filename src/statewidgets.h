/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef STATEWIDGETS_H
#define STATEWIDGETS_H

#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QRadioButton>
#include <QSpinBox>
#include <QStringList>
#include <QWidget>

// Whether the application put the widget there. A spin box's or editable
// combo's internal editor is a child with the same name for every instance,
// so a stored value under it would mean nothing; an unnamed widget would share
// the key "" with every other one.
inline bool isApplicationWidget(const QWidget *widget)
{
    if (widget->objectName().isEmpty()) {
        return false;
    }

    const QWidget *parent = widget->parentWidget();
    if (!parent) {
        return true;
    }

    return !parent->metaObject()->inherits(&QAbstractSpinBox::staticMetaObject)
           && !parent->metaObject()->inherits(&QComboBox::staticMetaObject);
}

// The seven widget types the session format knows. MainWindow fills the
// production registry; the walk below serves the debug assertion and tests.
struct StateWidgetLists {
    QList<QLineEdit *> lineEdits;
    QList<QCheckBox *> checkBoxes;
    QList<QComboBox *> comboBoxes;
    QList<QRadioButton *> radioButtons;
    QList<QSpinBox *> spinBoxes;
    QList<QDoubleSpinBox *> doubleSpinBoxes;
    QList<QListWidget *> listWidgets;
};

// The object names of every widget in the lists, for comparing a registry
// with the window's actual widgets.
inline QStringList stateWidgetNames(const StateWidgetLists &widgets)
{
    QStringList names;

    const auto append = [&names](const auto &list) {
        for (const auto *widget : list) {
            names << widget->objectName();
        }
    };

    append(widgets.lineEdits);
    append(widgets.checkBoxes);
    append(widgets.comboBoxes);
    append(widgets.radioButtons);
    append(widgets.spinBoxes);
    append(widgets.doubleSpinBoxes);
    append(widgets.listWidgets);
    names.sort();
    return names;
}

inline StateWidgetLists collectStateWidgets(QWidget *root)
{
    StateWidgetLists lists;

    const auto lineEdits = root->findChildren<QLineEdit *>();
    for (QLineEdit *widget : lineEdits) {
        if (isApplicationWidget(widget)) {
            lists.lineEdits << widget;
        }
    }
    const auto checkBoxes = root->findChildren<QCheckBox *>();
    for (QCheckBox *widget : checkBoxes) {
        if (isApplicationWidget(widget)) {
            lists.checkBoxes << widget;
        }
    }
    const auto comboBoxes = root->findChildren<QComboBox *>();
    for (QComboBox *widget : comboBoxes) {
        if (isApplicationWidget(widget)) {
            lists.comboBoxes << widget;
        }
    }
    const auto radioButtons = root->findChildren<QRadioButton *>();
    for (QRadioButton *widget : radioButtons) {
        if (isApplicationWidget(widget)) {
            lists.radioButtons << widget;
        }
    }
    const auto spinBoxes = root->findChildren<QSpinBox *>();
    for (QSpinBox *widget : spinBoxes) {
        if (isApplicationWidget(widget)) {
            lists.spinBoxes << widget;
        }
    }
    const auto doubleSpinBoxes = root->findChildren<QDoubleSpinBox *>();
    for (QDoubleSpinBox *widget : doubleSpinBoxes) {
        if (isApplicationWidget(widget)) {
            lists.doubleSpinBoxes << widget;
        }
    }
    const auto listWidgets = root->findChildren<QListWidget *>();
    for (QListWidget *widget : listWidgets) {
        if (isApplicationWidget(widget)) {
            lists.listWidgets << widget;
        }
    }

    return lists;
}

#endif // STATEWIDGETS_H
