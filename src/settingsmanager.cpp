/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "settingsmanager.h"

#include "fileutils.h"

#include <QCoreApplication>
#include <QFile>
#include <QStringDecoder>
#include <QStringTokenizer>

#include <algorithm>

namespace
{
std::unique_ptr<QSettings> makeSettings()
{
    return std::make_unique<QSettings>(QSettings::IniFormat, QSettings::UserScope,
                                       QCoreApplication::applicationName(),
                                       QStringLiteral("settings"));
}
} // namespace

QString SettingsManager::errorText(QSettings::Status status, const QString &file)
{
    switch (status) {
    case QSettings::AccessError:
        return QCoreApplication::translate(
                   "SettingsManager",
                   "The settings could not be written to “%1”. Check the file permissions.")
            .arg(file);
    case QSettings::FormatError:
        return QCoreApplication::translate("SettingsManager",
                                           "The settings file “%1” is not in a readable format.")
            .arg(file);
    case QSettings::NoError:
        break;
    }
    return {};
}

// QSettings tolerates more than a strict INI file and drops what it cannot
// parse, so a malformed file has to be recognized before a rewrite.
bool SettingsManager::isWellFormedIni(const QByteArray &contents)
{
    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString text = decoder.decode(contents);
    if (decoder.hasError()) {
        return false;
    }

    // A byte order mark is not part of the first line.
    QStringView body = QStringView(text);
    if (body.startsWith(QChar(0xFEFF))) {
        body = body.mid(1);
    }

    const auto lineIsValid = [](QStringView raw) {
        const QStringView line = raw.trimmed();
        if (line.isEmpty()) {
            return true;
        }
        if (line.startsWith(QLatin1Char(';')) || line.startsWith(QLatin1Char('#'))) {
            return true;
        }
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))
            && line.size() > 2) {
            return true;
        }
        return line.indexOf(QLatin1Char('=')) > 0;
    };
    return std::ranges::all_of(QStringTokenizer(body, QLatin1Char('\n')), lineIsValid);
}

SettingsManager::SettingsManager() : m_settings(makeSettings()) {}

SettingsManager &SettingsManager::instance()
{
    static SettingsManager instance;
    return instance;
}

void SettingsManager::setKey(const QString &key, const QVariant &value)
{
    m_pending.insert(key, value);
}

void SettingsManager::discardPending()
{
    m_pending.clear();
}

bool SettingsManager::moveFileAside(QString *backupPath, QString *errorMessage)
{
    if (backupPath) {
        backupPath->clear();
    }
    if (errorMessage) {
        errorMessage->clear();
    }

    // Bump the suffix until the backup name is free.
    const QString path = fileName();
    const QString backup = uniqueBackupPath(path);
    if (!QFile::rename(path, backup)) {
        if (errorMessage) {
            *errorMessage = QCoreApplication::translate(
                                "SettingsManager", "The settings file could not be moved to “%1”.")
                                .arg(backup);
        }
        return false;
    }
    // The read instance still holds the moved file's error; start over on the
    // now absent path.
    m_settings = makeSettings();
    if (backupPath) {
        *backupPath = backup;
    }
    return true;
}

QSettings::Status SettingsManager::lastStatus() const
{
    return m_lastStatus;
}

bool SettingsManager::sync(QString *errorMessage)
{
    if (errorMessage) {
        errorMessage->clear();
    }
    m_lastStatus = QSettings::NoError;
    if (m_pending.isEmpty()) {
        return true;
    }

    const QString path = fileName();

    // The writer's fresh instance shares Qt's in-process parse cache with the
    // reader, so it can report NoError for a file that did not parse. Check
    // the bytes that are on disk now.
    bool fileExists = false;
    QByteArray contents;
    {
        QFile file(path);
        fileExists = file.exists();
        if (fileExists) {
            if (!file.open(QIODevice::ReadOnly)) {
                m_lastStatus = QSettings::AccessError;
                if (errorMessage) {
                    *errorMessage = errorText(m_lastStatus, path);
                }
                return false;
            }
            contents = file.readAll();
        }
    }
    if (fileExists && !isWellFormedIni(contents)) {
        m_lastStatus = QSettings::FormatError;
        if (errorMessage) {
            *errorMessage = errorText(m_lastStatus, path);
        }
        return false;
    }

    // An error from an earlier read can outlive the file it came from. Reload
    // the bytes on disk before refusing; the strict check above is the
    // authority for the file as it is now.
    if (m_settings->status() != QSettings::NoError) {
        m_settings = makeSettings();
        (void)m_settings->allKeys();
        if (m_settings->status() != QSettings::NoError) {
            m_lastStatus = m_settings->status();
            if (errorMessage) {
                *errorMessage = errorText(m_lastStatus, path);
            }
            return false;
        }
    }

    // A fresh instance reads the file as it is now.
    QSettings writer(QSettings::IniFormat, QSettings::UserScope,
                     QCoreApplication::applicationName(), QStringLiteral("settings"));

    // Read first: writing a malformed file would keep only the parsed part
    // before reporting the error.
    (void)writer.allKeys();
    if (writer.status() != QSettings::NoError) {
        m_lastStatus = writer.status();
        if (errorMessage) {
            *errorMessage = errorText(m_lastStatus, path);
        }
        return false;
    }

    for (auto it = m_pending.cbegin(); it != m_pending.cend(); ++it) {
        writer.setValue(it.key(), it.value());
    }
    writer.sync();
    m_lastStatus = writer.status();
    if (m_lastStatus != QSettings::NoError) {
        if (errorMessage) {
            *errorMessage = errorText(m_lastStatus, path);
        }
        return false;
    }

    m_pending.clear();
    // Start the read instance again from the file just written.
    m_settings = makeSettings();
    return true;
}

QSettings::Status SettingsManager::status() const
{
    const QSettings::Status readStatus = m_settings->status();
    return readStatus != QSettings::NoError ? readStatus : m_lastStatus;
}

QString SettingsManager::fileName() const
{
    return m_settings->fileName();
}
