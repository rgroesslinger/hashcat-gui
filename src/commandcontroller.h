/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef COMMANDCONTROLLER_H
#define COMMANDCONTROLLER_H

#include "hashcatenvironment.h"
#include "hashcatoptions.h"
#include "masklibrary.h"
#include "statewidgets.h"

#include <QObject>
#include <QStringList>
#include <QTimer>

namespace Ui
{
class MainWindow;
}

// The command line as the form builds it: the option values, the debounced
// preview, and the bulk-write guard that keeps a session apply from rebuilding
// it once per widget.
class CommandController : public QObject
{
    Q_OBJECT

public:
    CommandController(Ui::MainWindow &ui, const StateWidgetLists &widgets,
                      QObject *parent = nullptr,
                      HashcatEnvironment environment = HashcatEnvironment::fromSettings());

    void setEnvironment(const HashcatEnvironment &environment);
    [[nodiscard]] HashcatOptions collectOptions() const;
    [[nodiscard]] QStringList arguments() const;
    [[nodiscard]] QString previewText() const;
    // The preview for a mask library preset with the current form's other
    // options: nothing in the form is changed.
    [[nodiscard]] QString previewTextForPreset(const MaskLibrary::Preset &preset) const;
    [[nodiscard]] int rebuildCount() const;

    // Suppresses rebuilds for a bulk write; the caller rebuilds once after it.
    class Silence
    {
    public:
        explicit Silence(CommandController &controller);
        ~Silence();
        Silence(const Silence &) = delete;
        Silence &operator=(const Silence &) = delete;
        Silence(Silence &&) = delete;
        Silence &operator=(Silence &&) = delete;

    private:
        CommandController &m_controller;
    };

public slots:
    void scheduleRebuild();
    void rebuild();

private:
    [[nodiscard]] QString previewTextFor(const HashcatOptions &options) const;

    Ui::MainWindow &m_ui;
    const StateWidgetLists &m_widgets;
    HashcatEnvironment m_environment;
    QTimer m_timer;
    int m_silenceDepth = 0;
    int m_rebuildCount = 0;
};

#endif // COMMANDCONTROLLER_H
