/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "charsetrows.h"

#include "ui_mainwindow.h"

CharsetRows charsetRows(const Ui::MainWindow &ui)
{
    return {
        {ui.checkBox_custom_charset1, ui.checkBox_custom_charset2, ui.checkBox_custom_charset3,
         ui.checkBox_custom_charset4, ui.checkBox_custom_charset5, ui.checkBox_custom_charset6,
         ui.checkBox_custom_charset7, ui.checkBox_custom_charset8},
        {ui.lineEdit_custom_charset1, ui.lineEdit_custom_charset2, ui.lineEdit_custom_charset3,
         ui.lineEdit_custom_charset4, ui.lineEdit_custom_charset5, ui.lineEdit_custom_charset6,
         ui.lineEdit_custom_charset7, ui.lineEdit_custom_charset8},
        {ui.pushButton_open_custom_charset1, ui.pushButton_open_custom_charset2,
         ui.pushButton_open_custom_charset3, ui.pushButton_open_custom_charset4,
         ui.pushButton_open_custom_charset5, ui.pushButton_open_custom_charset6,
         ui.pushButton_open_custom_charset7, ui.pushButton_open_custom_charset8},
    };
}
