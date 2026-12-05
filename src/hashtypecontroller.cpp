/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "hashtypecontroller.h"

#include "appconstants.h"
#include "commandcontroller.h"
#include "executable.h"
#include "settingsmanager.h"
#include "ui_mainwindow.h"

#include <QComboBox>
#include <QLineEdit>
#include <QMap>

HashTypeController::HashTypeController(Ui::MainWindow &ui, CommandController &command,
                                       QObject *parent)
    : QObject(parent), m_ui(ui), m_command(command), m_loader(this),
      m_baseToolTip(ui.comboBox_hash_type->toolTip())
{
    connect(&m_loader, &HashTypeLoader::loadingChanged, this, [this](bool loading) {
        m_ui.comboBox_hash_type->setEnabled(!loading);
        emit busyChanged(loading);
        if (loading) {
            m_ui.comboBox_hash_type->setToolTip(tr("Updating…"));
        }
    });
    connect(
        &m_loader, &HashTypeLoader::loaded, this, [this](const QMap<quint32, QString> &hashTypes) {
            QString problem;
            bool fromSession = false;
            {
                const CommandController::Silence silence(m_command);
                const QVariant previous = m_ui.comboBox_hash_type->currentData();
                const int previousId = previous.isValid() ? previous.toInt() : -1;
                const bool hasPrevious =
                    m_ui.comboBox_hash_type->currentIndex() >= 0
                    && (previousId >= 0 || previousId == AppConstants::Hashcat::AutoDetectHashType);

                m_ui.comboBox_hash_type->clear();
                addAutoDetect();
                for (auto it = hashTypes.constBegin(); it != hashTypes.constEnd(); ++it) {
                    m_ui.comboBox_hash_type->addItem(it.value(), it.key());
                }
                m_ui.comboBox_hash_type->setToolTip(m_baseToolTip);
                m_path = m_loader.queriedPath();
                m_needsRetry = false;

                fromSession = hasPending();
                problem = applyPending(hasPrevious ? previousId
                                                   : AppConstants::Hashcat::AutoDetectHashType,
                                       fromSession);
            }
            m_command.rebuild();
            if (!problem.isEmpty()) {
                emit warningRequested(fromSession ? tr("Session warning") : tr("Hash type changed"),
                                      problem, false);
            }
        });
    connect(&m_loader, &HashTypeLoader::failed, this, [this](const HashTypeFailure &failure) {
        const bool keepList = failure.kind == HashTypeFailure::Kind::Unparseable
                              && !m_path.isEmpty() && m_path == m_loader.queriedPath()
                              && m_ui.comboBox_hash_type->count() > 0;
        if (keepList) {
            m_needsRetry = true;
        } else {
            reset();
        }

        m_ui.comboBox_hash_type->setToolTip(
            keepList ? tr("The hash types could not be refreshed; showing the previous list.")
                     : tr("The hash types could not be loaded. Check the hashcat path in "
                          "Settings."));

        QString error = tr("Failed to obtain supported hash types.\nError: %1").arg(failure.detail);
        bool richText = false;
#ifdef Q_OS_WIN
        if (failure.kind == HashTypeFailure::Kind::Timeout) {
            error = tr("Failed to obtain supported hash types.\nError: %1")
                        .arg(failure.detail.toHtmlEscaped());
            error += tr("\n\nThis can be caused by Windows Defender or other "
                        "antivirus software. See the <a href=\"%1\">FAQ entry</a> "
                        "for a remedy.")
                         .arg(QString(AppConstants::Urls::FaqHashTypesTimeout));
            error.replace(QLatin1Char('\n'), QStringLiteral("<br>"));
            richText = true;
        }
#endif
        emit warningRequested(tr("Failed to load hash types"), error, richText);
    });
}

void HashTypeController::reload(const QString &fileMenuLabel, const QString &settingsMenuLabel)
{
    const QString hashcatPath =
        SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath);
    const QString resolved = Executable::resolve(hashcatPath);
    if (resolved.isEmpty()) {
        reset();
        m_ui.comboBox_hash_type->setToolTip(
            hashcatPath.isEmpty()
                ? tr("Set the hashcat path under %1 → %2 to load the available hash types.")
                      .arg(fileMenuLabel, settingsMenuLabel)
                : tr("The configured hashcat executable is not found: %1").arg(hashcatPath));
    }
    m_loader.reload(resolved);
}

bool HashTypeController::shouldReload() const
{
    const QString hashcatPath =
        SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath);
    return Executable::resolve(hashcatPath) != m_loader.queriedPath() || m_needsRetry
           || (m_path.isEmpty() && !m_loader.isLoading());
}

void HashTypeController::addAutoDetect()
{
    m_ui.comboBox_hash_type->addItem(tr("Auto-detect"), AppConstants::Hashcat::AutoDetectHashType);
}

void HashTypeController::reset()
{
    m_ui.comboBox_hash_type->clear();
    addAutoDetect();
    m_path.clear();
    m_needsRetry = false;
}

void HashTypeController::editingFinished()
{
    commitEditor();
}

int HashTypeController::itemForTypedText(const QString &text) const
{
    QComboBox *combo = m_ui.comboBox_hash_type;
    const QString typed = text.trimmed();
    if (typed.isEmpty()) {
        return -1;
    }

    // A full item text, without regard to case, like the completer.
    for (int i = 0; i < combo->count(); ++i) {
        if (combo->itemText(i).compare(typed, Qt::CaseInsensitive) == 0) {
            return i;
        }
    }

    // A bare id selects its entry; a user may also type "2500 | something".
    bool numeric = false;
    const int id = typed.toInt(&numeric);
    if (numeric) {
        const int index = combo->findData(id);
        if (index >= 0) {
            return index;
        }
    }
    const qsizetype separator = typed.indexOf(QStringLiteral(" | "));
    if (separator > 0) {
        bool prefixIsId = false;
        const int prefix = typed.left(separator).toInt(&prefixIsId);
        if (prefixIsId) {
            const int index = combo->findData(prefix);
            if (index >= 0) {
                return index;
            }
        }
    }

    // A unique mode name, with or without the "<id> | " prefix. Two entries
    // sharing a name are ambiguous and keep the current selection.
    int match = -1;
    for (int i = 0; i < combo->count(); ++i) {
        const QString item = combo->itemText(i);
        const qsizetype itemSeparator = item.indexOf(QStringLiteral(" | "));
        const QString name = itemSeparator >= 0 ? item.mid(itemSeparator + 3) : item;
        if (name.compare(typed, Qt::CaseInsensitive) == 0) {
            if (match >= 0) {
                return -1;
            }
            match = i;
        }
    }
    return match;
}

void HashTypeController::commitEditor()
{
    QComboBox *combo = m_ui.comboBox_hash_type;
    QLineEdit *editor = combo->lineEdit();

    const int typed = itemForTypedText(editor->text());
    if (typed >= 0) {
        combo->setCurrentIndex(typed);
    }

    const int current = combo->currentIndex();
    editor->setText(current >= 0 ? combo->itemText(current) : QString());
}

bool HashTypeController::hasPending() const
{
    return m_pendingId >= 0 || m_pendingId == AppConstants::Hashcat::AutoDetectHashType;
}

int HashTypeController::pendingId() const
{
    return m_pendingId;
}

void HashTypeController::setPendingId(int id)
{
    m_pendingId = id;
}

QString HashTypeController::restoreFromSession(const QJsonObject &values)
{
    const int id = values.value(QStringLiteral("comboBox_hash_type")).toInt(-1);
    const bool namesType = id >= 0 || id == AppConstants::Hashcat::AutoDetectHashType;

    if (m_path.isEmpty()) {
        m_pendingId = namesType ? id : -1;
        return {};
    }

    if (namesType) {
        const int index = m_ui.comboBox_hash_type->findData(id);
        if (index < 0) {
            const int autoIndex =
                m_ui.comboBox_hash_type->findData(AppConstants::Hashcat::AutoDetectHashType);
            if (autoIndex >= 0) {
                m_ui.comboBox_hash_type->setCurrentIndex(autoIndex);
            }
            m_pendingId = -1;
            return tr("The session names the hash type %1, which this hashcat version does not "
                      "support.")
                .arg(id);
        }
        m_ui.comboBox_hash_type->setCurrentIndex(index);
    }

    m_pendingId = -1;
    return {};
}

QString HashTypeController::applyPending(int fallbackId, bool fromSession)
{
    const int pending = m_pendingId;
    const bool hasPendingId = hasPending();
    const int requested = hasPendingId ? pending : fallbackId;

    QString problem;
    const int index = m_ui.comboBox_hash_type->findData(requested);
    if (index >= 0) {
        m_ui.comboBox_hash_type->setCurrentIndex(index);
    } else {
        const int autoIndex =
            m_ui.comboBox_hash_type->findData(AppConstants::Hashcat::AutoDetectHashType);
        if (autoIndex >= 0) {
            m_ui.comboBox_hash_type->setCurrentIndex(autoIndex);
        }
        if (requested >= 0) {
            problem = fromSession
                          ? tr("The session names the hash type %1, which this hashcat version "
                               "does not support. Auto-detect was selected.")
                                .arg(requested)
                          : tr("The selected hash type %1 is not offered by this hashcat "
                               "version. Auto-detect was selected.")
                                .arg(requested);
        }
    }

    m_pendingId = -1;
    return problem;
}

bool HashTypeController::isLoading() const
{
    return m_loader.isLoading();
}

bool HashTypeController::hasLoadedPath() const
{
    return !m_path.isEmpty();
}
