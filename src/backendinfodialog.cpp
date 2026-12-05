/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "backendinfodialog.h"

#include "appconstants.h"
#include "executable.h"
#include "hashcatrunner.h"
#include "settingsmanager.h"
#include "shortcutregistry.h"
#include "ui_backendinfodialog.h"

#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QFutureWatcher>
#include <QKeySequence>
#include <QProcess>
#include <QPushButton>
#include <QStringList>
#include <QTextCursor>

#include <memory>
#include <utility>

namespace
{
const ShortcutSpec kRefreshShortcut{
    "BackendInfoDialog",
    "refresh",
    QT_TRANSLATE_NOOP("BackendInfoDialog", "Backend information"),
    QT_TRANSLATE_NOOP("BackendInfoDialog", "Actions"),
    QT_TRANSLATE_NOOP("BackendInfoDialog", "&Refresh"),
    "F5",
    10,
};
[[maybe_unused]] const bool kRefreshShortcutRegistered =
    ShortcutRegistry::instance().add(kRefreshShortcut);
} // namespace

BackendInfoDialog::BackendInfoDialog(QWidget *parent, Query query)
    : QDialog(parent), ui(new Ui::BackendInfoDialog), m_query(std::move(query))
{
    ui->setupUi(this);
    ui->label_status->setTextFormat(Qt::PlainText);
    ui->plainTextEdit_output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    m_refreshButton = ui->buttonBox->addButton(tr("&Refresh"), QDialogButtonBox::ActionRole);
    m_refreshButton->setObjectName(QStringLiteral("pushButton_refresh"));
    m_refreshButton->setToolTip(tr("Query hashcat again for backend information."));
    m_refreshButton->setAutoDefault(false);
    m_refreshButton->setShortcut(ShortcutRegistry::sequence(kRefreshShortcut));

    m_stopButton = ui->buttonBox->addButton(tr("&Stop"), QDialogButtonBox::ActionRole);
    m_stopButton->setObjectName(QStringLiteral("pushButton_stop"));
    m_stopButton->setToolTip(tr("Stop the running query."));
    m_stopButton->setAutoDefault(false);
    m_stopButton->setEnabled(false);

    QPushButton *copyButton = ui->buttonBox->addButton(tr("&Copy"), QDialogButtonBox::ActionRole);
    copyButton->setObjectName(QStringLiteral("pushButton_copy"));
    copyButton->setToolTip(tr("Copy the backend information to the clipboard."));
    copyButton->setAutoDefault(false);

    QPushButton *closeButton = ui->buttonBox->addButton(QDialogButtonBox::Close);
    closeButton->setObjectName(QStringLiteral("pushButton_close"));
    closeButton->setText(tr("Cl&ose"));
    closeButton->setToolTip(tr("Close the dialog."));
    closeButton->setDefault(true);

    connect(m_refreshButton, &QPushButton::clicked, this, &BackendInfoDialog::refreshClicked);
    connect(m_stopButton, &QPushButton::clicked, this, &BackendInfoDialog::stopClicked);
    connect(copyButton, &QPushButton::clicked, this, [this] {
        ui->plainTextEdit_output->selectAll();
        ui->plainTextEdit_output->copy();
        QTextCursor cursor = ui->plainTextEdit_output->textCursor();
        cursor.clearSelection();
        ui->plainTextEdit_output->setTextCursor(cursor);
    });
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &BackendInfoDialog::reject);

    refreshClicked();
}

BackendInfoDialog::~BackendInfoDialog()
{
    teardownHashcatQuery(m_cancel, m_watcher);
    delete ui;
}

void BackendInfoDialog::refreshClicked()
{
    const QString configured =
        SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath);
    if (configured.isEmpty()) {
        showMessage(tr("No hashcat executable is configured. Set one in Settings."));
        return;
    }
    const QString resolved = Executable::resolve(configured);
    if (resolved.isEmpty()) {
        showMessage(tr("The configured hashcat executable is not found:\n%1").arg(configured));
        return;
    }

    // A second refresh kills the earlier query's process, not just its reply.
    resetHashcatQuery(m_cancel, m_watcher);
    m_watcher = std::make_unique<QFutureWatcher<HashcatResult>>(this);
    m_cancel = std::make_shared<std::atomic_bool>(false);

    ui->plainTextEdit_output->clear();
    showMessage(tr("Reading backend information…"));
    setBusy(true);

    connect(m_watcher.get(), &QFutureWatcher<HashcatResult>::finished, this, [this] {
        setBusy(false);
        const HashcatResult result = m_watcher->result();

        if (result.cancelled) {
            showMessage(tr("Backend query cancelled."));
            return;
        }
        if (result.timedOut) {
            showMessage(tr("hashcat timed out while reading backend information."));
            return;
        }
        if (result.truncated) {
            showMessage(tr("hashcat returned more output than expected."));
            return;
        }
        if (result.exitStatus != QProcess::NormalExit || result.exitCode != 0) {
            const QString detail = result.standardError.simplified();
            showMessage(detail.isEmpty()
                            ? tr("hashcat could not read backend information.")
                            : tr("hashcat could not read backend information:\n%1").arg(detail));
            return;
        }

        // Verbatim: a parsed device model would rot as backends change.
        ui->plainTextEdit_output->setPlainText(result.standardOutput);
        showMessage(tr("Backend information reported by hashcat."));
    });

    // Own session: probes would otherwise collide on hashcat's pidfile.
    QStringList args;
    args << AppConstants::Hashcat::BackendInfo << AppConstants::Hashcat::LogfileDisable
         << QStringLiteral("--session=%1")
                .arg(HashcatRunner::uniqueSession(AppConstants::Hashcat::BackendInfoSessionPrefix));
    m_watcher->setFuture(
        m_query(resolved, args, AppConstants::Hashcat::BackendInfoTimeoutMs, m_cancel));
}

void BackendInfoDialog::reject()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    QDialog::reject();
}

void BackendInfoDialog::stopClicked()
{
    if (m_cancel) {
        m_cancel->store(true);
    }
    // The finished handler re-enables Refresh once the runner has killed and
    // reaped the process. Re-enabling now would let a second query hit
    // hashcat's single-instance pid lock while this one is still alive.
}

void BackendInfoDialog::setBusy(bool busy)
{
    m_refreshButton->setEnabled(!busy);
    m_stopButton->setEnabled(busy);
}

void BackendInfoDialog::showMessage(const QString &message)
{
    ui->label_status->setText(message);
}
