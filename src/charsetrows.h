/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef CHARSETROWS_H
#define CHARSETROWS_H

#include <array>

class QCheckBox;
class QLineEdit;
class QPushButton;

namespace Ui
{
class MainWindow;
}

// The eight custom charset rows in slot order.
struct CharsetRows {
    std::array<QCheckBox *, 8> boxes{};
    std::array<QLineEdit *, 8> edits{};
    std::array<QPushButton *, 8> browse{};
};

CharsetRows charsetRows(const Ui::MainWindow &ui);

#endif // CHARSETROWS_H
