/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MASKCONTROLLER_H
#define MASKCONTROLLER_H

#include "masklibrary.h"
#include "usermasklibrary.h"

#include <QObject>
#include <array>
#include <functional>
#include <memory>

class HashcatEnvironment;
class MaskLibraryDialog;
class QWidget;

namespace Ui
{
class MainWindow;
}

// Owns the mask form, file pickers, feedback, presets and template store.
class MaskController : public QObject
{
    Q_OBJECT

public:
    explicit MaskController(Ui::MainWindow &ui, HashcatEnvironment &environment,
                            QObject *parent = nullptr);

    void connectSignals();
    void refresh();

    [[nodiscard]] MaskLibrary::Preset currentPreset() const;
    void applyPreset(const MaskLibrary::Preset &preset);
    [[nodiscard]] std::unique_ptr<MaskLibraryDialog> makeDialog(QWidget *parent);

    [[nodiscard]] std::array<QString, 8> currentCharsetValues() const;
    void updateFeedback();
    void setSuppressFeedback(bool suppress);
    void
    setCommandPreviewProvider(std::function<QString(const MaskLibrary::Preset &)> previewProvider);

private slots:
    void maskLibraryClicked();
    void openMaskFileClicked();
    void openCustomCharsetFile(int index);

private:
    [[nodiscard]] AttackMode currentAttackMode() const;
    [[nodiscard]] QString resolvedPath() const;
    [[nodiscard]] MaskLibrary::Preset formPreset() const;

    Ui::MainWindow *m_ui;
    HashcatEnvironment *m_environment;
    // Loaded on first dialog open and shared across dialogs.
    std::unique_ptr<MaskLibraryStore> m_store;
    std::function<QString(const MaskLibrary::Preset &)> m_commandPreviewProvider;
    bool m_suppressFeedback = false;
};

#endif // MASKCONTROLLER_H
