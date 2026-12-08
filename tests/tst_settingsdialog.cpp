/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "appearance.h"
#include "hashcatquerytesthelpers.h"
#include "settingsdialog.h"
#include "settingsmanager.h"
#include "statefile.h"
#include "terminalcatalog.h"
#include "testenvironment.h"
#include "ui_settingsdialog.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGroupBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QStringList>
#include <QThread>
#include <QTimer>
#include <iterator>

namespace
{

// The bytes of a file the test needs to prove unchanged.
QByteArray fileContents(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

// The value an imported setting takes in the dialog, and the value the dialog
// shows for it. A key that neither knows is a key the dialog does not have a
// widget for - which is what the test is about.
QJsonValue importableValue(QLatin1StringView key, const Ui::SettingsDialog &ui)
{
    if (key == AppConstants::SettingsKeys::HashcatPath) {
        return QStringLiteral("/imported/hashcat");
    }
    if (key == AppConstants::SettingsKeys::Terminal) {
        // The combo lists every supported terminal, so pick an installed one:
        // a disabled entry is not applied and would only exercise the note.
        const auto *model = qobject_cast<const QStandardItemModel *>(ui.comboBox_terminal->model());
        for (int row = 0; row < ui.comboBox_terminal->count(); ++row) {
            if (!model || (model->item(row) && model->item(row)->isEnabled())) {
                return ui.comboBox_terminal->itemText(row);
            }
        }
        return QString();
    }
    if (key == AppConstants::SettingsKeys::UseShortParameters) {
        return !ui.checkBox_use_short_parameters->isChecked();
    }
    if (key == AppConstants::SettingsKeys::ShowLaunchCommand) {
        return !ui.checkBox_show_launch_command->isChecked();
    }
    if (key == AppConstants::SettingsKeys::RestoreSession) {
        return !ui.checkBox_restore_session->isChecked();
    }
    if (key == AppConstants::SettingsKeys::ColorScheme) {
        return QStringLiteral("dark");
    }
    if (key == AppConstants::SettingsKeys::Language) {
        return QStringLiteral("de");
    }
    return {};
}

// No process and no answer: tests that do not look at the version row must not
// depend on a hashcat on the test machine.
HashcatQuery quietQuery()
{
    return cannedQuery(normalResult());
}

bool dialogShows(const Ui::SettingsDialog &ui, QLatin1StringView key, const QJsonValue &value)
{
    if (key == AppConstants::SettingsKeys::HashcatPath) {
        return ui.lineEdit_hc_path->text() == value.toString();
    }
    if (key == AppConstants::SettingsKeys::Terminal) {
        return ui.comboBox_terminal->currentText() == value.toString();
    }
    if (key == AppConstants::SettingsKeys::UseShortParameters) {
        return ui.checkBox_use_short_parameters->isChecked() == value.toBool();
    }
    if (key == AppConstants::SettingsKeys::ShowLaunchCommand) {
        return ui.checkBox_show_launch_command->isChecked() == value.toBool();
    }
    if (key == AppConstants::SettingsKeys::RestoreSession) {
        return ui.checkBox_restore_session->isChecked() == value.toBool();
    }
    if (key == AppConstants::SettingsKeys::ColorScheme) {
        return ui.comboBox_color_scheme->currentData().toString() == value.toString();
    }
    if (key == AppConstants::SettingsKeys::Language) {
        return ui.comboBox_language->currentData().toString() == value.toString();
    }
    return false;
}

} // namespace

// The language setting and the executable check: does the combo carry locale
// codes all the way into the settings, does a stale code stay quiet until
// the user actually picks a language, and does selectPathClicked() turn away
// a file that cannot be executed?
class TestSettingsDialog : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void languageComboStoresLocaleCodes();
    void unknownLanguageCodeFallsBackToSystemDefault();
    void staleLanguageCodeDoesNotDemandARestart();
    void selectPathClickedAcceptsAnExecutable();
    void selectPathClickedRejectsAPlainFile();
    void restoreSessionFollowsTheSetting();
    void showLaunchCommandFollowsTheSetting();
    void shortenPathOnlyShortensTheHomeDirectory();
    void showsWhereTheFilesAreStored();
    void hashcatPathStatusFollowsTheField();
    void compatibleVersionShowsTheStandardCheckmark();
    void oldVersionIsNamedAndOffersAnUpgrade();
    void aVersionSuffixStillComparesAsARelease();
    void anUnparsableVersionKeepsTheStatusHidden();
    void aSupersededPathDoesNotShowItsVersion();
    void detectsHashcatFromPathWhenNoPathConfigured();
    void doesNotReplaceAConfiguredPath();
    void leavesThePathEmptyWhenHashcatIsNotOnPath();
    void terminalStatusFollowsTheCombo();
    void terminalComboListsEverySupportedTerminal();
    void terminalComboExplainsWhenNoneIsInstalled();
    void aListedTerminalThatIsNotInstalledIsRefused();
    void aMissingConfiguredTerminalSurvivesTheSave();
    void anImportedEmptyTerminalStillSavesEmpty();
    void saveIsTheDefaultButton();
    void mnemonicsAreUnique();
    void savedSettingsHoldTheKnownSettings();
    void syncRefusesToOverwriteAMalformedFile();
    void syncRefusesAFileWithAnUnparsableLine();
    void iniFileStructureIsChecked();
    void moveFileAsidePreservesTheFileAndSaves();
    void aFailedSaveKeepsTheStoredValues();
    void aMalformedSaveOffersToMoveTheFileAside();
    void savedSettingsCoverEveryKnownKey();
    void everyKnownKeyIsTypeChecked();
    void wrongTypedSettingFallsBackToDefault();
    void everyKnownKeyIsApplied();
    void theImportedHashcatPathIsNamedWhenItIsMissing();
    void importSettingsFillsTheDialog();
    void importSettingsAppliesEmptyValues();
    void importSettingsNamesTheUnknownKeys();
    void importSettingsDoesNotApplyAValueOfTheWrongType();
    void colorSchemeFollowsTheSetting();
    void fitsItsContent();
    void groupBoxesShareOneTitleAlignment();
    void aWrappedStatusMessageIsNotClipped();
    void aWrappedStatusAfterAOneLineVerdictIsNotClipped();
};

// Every test starts from the same settings: init() clears the ini, so the
// order the slots run in stops mattering.
void TestSettingsDialog::init()
{
    TestEnvironment::resetSettings();

    // The scheme is a property of the whole application, so reset it as well:
    // a test that applied one cannot leak it into the next.
    Appearance::applyColorScheme(QString());
}

// System default plus one row per catalog, each shown in its own language
// and carrying the locale code as item data - and the code is what reaches
// the settings, never the display text.
void TestSettingsDialog::languageComboStoresLocaleCodes()
{
    SettingsDialog dialog(nullptr, quietQuery());

    const int languages = int(std::size(AppConstants::Languages::Available));
    QCOMPARE(dialog.ui->comboBox_language->count(), languages + 1);
    QCOMPARE(dialog.ui->comboBox_language->itemData(0).toString(), QString());

    for (int i = 0; i < languages; ++i) {
        const auto &language = AppConstants::Languages::Available.at(i);
        QCOMPARE(dialog.ui->comboBox_language->itemData(i + 1).toString(),
                 QString::fromUtf8(language.code));
        // shown in the language's own name, not an English word for it
        QCOMPARE(dialog.ui->comboBox_language->itemText(i + 1), QString::fromUtf8(language.name));
    }

    // Move to "Deutsch" and save: the stored value is the code, not the
    // name and not the display text. The restart dialog for this real
    // change is what the recorder catches instead of blocking on. Selecting
    // by code keeps this independent of the order the languages are listed in.
    const int deIndex = dialog.ui->comboBox_language->findData(QStringLiteral("de"));
    QVERIFY(deIndex >= 0);
    dialog.ui->comboBox_language->setCurrentIndex(deIndex);
    QCOMPARE(dialog.ui->comboBox_language->currentData().toString(), QStringLiteral("de"));

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));

    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::Language),
             QStringLiteral("de"));

    QVERIFY(recorder.messageBoxSeen);
    QCOMPARE(recorder.title, QStringLiteral("Restart required"));
}

// A code we no longer offer (a hand-edited file, a removed catalog): the
// combo falls back to what a fresh install would show, and opening the
// dialog alone must not rewrite the stored value behind the user's back.
void TestSettingsDialog::unknownLanguageCodeFallsBackToSystemDefault()
{
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::Language, QStringLiteral("xx"));

    SettingsDialog dialog(nullptr, quietQuery());
    QCOMPARE(dialog.ui->comboBox_language->currentIndex(), 0);
    QCOMPARE(dialog.ui->comboBox_language->currentData().toString(), QString());

    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::Language),
             QStringLiteral("xx"));
}

// The regression the stale-code fallback used to set off: with a code no
// longer offered stored and the combo showing "System default", saving after
// changing only the hashcat path is no language change at all - no restart
// dialog, no rewrite of the key to something the user never picked.
void TestSettingsDialog::staleLanguageCodeDoesNotDemandARestart()
{
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::Language, QStringLiteral("xx"));

    SettingsDialog dialog(nullptr, quietQuery());
    dialog.ui->lineEdit_hc_path->setText(QStringLiteral("/opt/somewhere/hashcat"));

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));

    QVERIFY2(!recorder.messageBoxSeen,
             "a stale language code must not read as a pending language change");
    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath),
             QStringLiteral("/opt/somewhere/hashcat"));
    // what Save stores is what the combo showed
    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::Language),
             QString());
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
}

// The happy path of selectPathClicked(): a file that exists and runs fills
// the field, with the platform's own separator style.
void TestSettingsDialog::selectPathClickedAcceptsAnExecutable()
{
#ifdef Q_OS_WIN
    QSKIP("Windows opens a real file dialog that nothing here can drive");
#else
    const QString stub =
        TestEnvironment::writeShellStub(QStringLiteral("stub-hashcat.bin"), "#!/bin/sh\nexit 0\n");
    QVERIFY2(!stub.isEmpty(), "the shell stub could not be written");

    SettingsDialog dialog(nullptr, quietQuery());
    dialog.ui->lineEdit_hc_path->setText(QStringLiteral("/preset"));

    TestEnvironment::ModalRecorder recorder;
    recorder.pickFile = stub;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "selectPathClicked"));

    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QDir::toNativeSeparators(stub));
    QVERIFY2(!recorder.messageBoxSeen, "an executable was wrongly refused");
#endif
}

// The other half of the check: a file that exists but cannot be executed
// gets the warning, and the field keeps what it held.
void TestSettingsDialog::selectPathClickedRejectsAPlainFile()
{
#ifdef Q_OS_WIN
    QSKIP("Windows opens a real file dialog that nothing here can drive");
#else
    const QString plain = TestEnvironment::scratchDir().filePath(QStringLiteral("plain.bin"));
    QFile file(plain);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("not a program\n");
    file.close();

    SettingsDialog dialog(nullptr, quietQuery());
    dialog.ui->lineEdit_hc_path->setText(QStringLiteral("/preset"));

    TestEnvironment::ModalRecorder recorder;
    recorder.pickFile = plain;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "selectPathClicked"));

    QVERIFY(recorder.messageBoxSeen);
    QCOMPARE(recorder.title, QStringLiteral("Invalid file"));
    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QStringLiteral("/preset"));
#endif
}

// Whether the last session is restored at the next start is a setting, so
// the checkbox follows it and Save stores what it shows.
void TestSettingsDialog::restoreSessionFollowsTheSetting()
{
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::RestoreSession, false);

    SettingsDialog dialog(nullptr, quietQuery());
    QCOMPARE(dialog.ui->checkBox_restore_session->isChecked(), false);

    dialog.ui->checkBox_restore_session->setChecked(true);

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));

    QCOMPARE(SettingsManager::instance().getKey<bool>(AppConstants::SettingsKeys::RestoreSession),
             true);
}

// The command echo is a setting, so the checkbox follows it and Save stores
// what it shows.
void TestSettingsDialog::showLaunchCommandFollowsTheSetting()
{
    QVERIFY(!AppConstants::SettingsKeys::defaultOf<bool>(
        AppConstants::SettingsKeys::ShowLaunchCommand));
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::ShowLaunchCommand, true);

    SettingsDialog dialog(nullptr, quietQuery());
    QCOMPARE(dialog.ui->checkBox_show_launch_command->isChecked(), true);

    dialog.ui->checkBox_show_launch_command->setChecked(false);

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));

    QCOMPARE(
        SettingsManager::instance().getKey<bool>(AppConstants::SettingsKeys::ShowLaunchCommand),
        false);
}

// Only a path inside the home directory gets the tilde: a sibling folder
// whose name begins with the same letters is not in it.
void TestSettingsDialog::shortenPathOnlyShortensTheHomeDirectory()
{
    const QString home = QDir::homePath();

#ifdef Q_OS_WIN
    // On Windows a leading "~" is not usable, so the path is left as it is.
    QCOMPARE(SettingsDialog::shortenPath(home), home);
    QCOMPARE(SettingsDialog::shortenPath(home + QStringLiteral("/.config/hashcat-gui")),
             home + QStringLiteral("/.config/hashcat-gui"));
    QCOMPARE(SettingsDialog::shortenPath(home + QStringLiteral("Other/x")),
             home + QStringLiteral("Other/x"));
#else
    QCOMPARE(SettingsDialog::shortenPath(home), QStringLiteral("~"));
    QCOMPARE(SettingsDialog::shortenPath(home + QStringLiteral("/.config/hashcat-gui")),
             QStringLiteral("~/.config/hashcat-gui"));
    QCOMPARE(SettingsDialog::shortenPath(home + QStringLiteral("Other/x")),
             home + QStringLiteral("Other/x"));
#endif
}

// The dialog says where it keeps the settings and the session, so the user
// does not have to look them up in the documentation.
void TestSettingsDialog::showsWhereTheFilesAreStored()
{
    SettingsDialog dialog(nullptr, quietQuery());

    const QString settingsFile = SettingsManager::instance().fileName();
    QVERIFY(!settingsFile.isEmpty());
    QVERIFY(dialog.ui->lineEdit_settings_path->text().contains(QFileInfo(settingsFile).fileName()));

    // The harness itself: test mode is on and the ini went through the pin, so
    // a missing flag (which would write into ~/.config on Linux) or a Windows
    // run without configureSuite()'s setPath (%APPDATA%\<suite>\) is caught.
    QVERIFY(QStandardPaths::isTestModeEnabled());
    QVERIFY(SettingsManager::instance().fileName().startsWith(
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)));

    const QString sessionFile = StateFile::sessionFilePath();
    QVERIFY(dialog.ui->lineEdit_session_path->text().contains(QFileInfo(sessionFile).fileName()));

    // The settings live in a file on every platform now, so there is a
    // folder to open wherever the path is absolute.
    const bool settingsInFile = QFileInfo(settingsFile).isAbsolute();
    QCOMPARE(dialog.ui->pushButton_open_folder->isEnabled(), settingsInFile);

    const bool sessionInFile = QFileInfo(sessionFile).isAbsolute();
    QCOMPARE(dialog.ui->pushButton_open_session_folder->isEnabled(), sessionInFile);

    QVERIFY(dialog.ui->lineEdit_settings_path->isReadOnly());
    QVERIFY(dialog.ui->lineEdit_session_path->isReadOnly());
}

// The path is part of a setting the user may want to change by hand, and an
// executable that is not there is said right below it instead of only at the
// next launch.
void TestSettingsDialog::hashcatPathStatusFollowsTheField()
{
    SettingsDialog dialog(nullptr, quietQuery());

    // The dialog may already offer the hashcat it found on this machine's
    // PATH; the empty state is what this test is about.
    dialog.ui->lineEdit_hc_path->clear();

    QVERIFY2(!dialog.ui->lineEdit_hc_path->isReadOnly(),
             "the path could not be cleared or typed by hand");
    // A fresh install has no path, and the dialog says that hashcat cannot
    // be started without one.
    QVERIFY(!dialog.ui->label_hashcat_status->isHidden());
    QVERIFY(!dialog.ui->label_hashcat_status->text().isEmpty());
    QVERIFY(!dialog.ui->label_download->isHidden());

    const QString stub =
        TestEnvironment::writeSearchableExecutable(QStringLiteral("stub-hashcat-status.exe"));
    QVERIFY2(!stub.isEmpty(), "the stand-in executable could not be written");

    dialog.ui->lineEdit_hc_path->setText(stub);
    QVERIFY2(dialog.ui->label_hashcat_status->isHidden(),
             "an executable path was reported as missing");
    QVERIFY2(dialog.ui->label_download->isHidden(),
             "the download hint survived a configured executable");

    dialog.ui->lineEdit_hc_path->setText(QStringLiteral("/does/not/exist/hashcat"));
    QVERIFY2(!dialog.ui->label_hashcat_status->isHidden(),
             "a path that is not there was not reported");
    QVERIFY2(!dialog.ui->label_download->isHidden(),
             "the download hint did not return for a missing executable");
}

// A supported version is named under the path with the standard checkmark.
void TestSettingsDialog::compatibleVersionShowsTheStandardCheckmark()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString stub = fakeProgram(directory);
    QVERIFY2(!stub.isEmpty(), "the stand-in executable could not be written");

    QStringList arguments;
    const QString release = QString(AppConstants::Hashcat::MinimumVersion);
    SettingsDialog dialog(
        nullptr, cannedQuery(normalResult(QStringLiteral("v%1").arg(release)), &arguments));
    dialog.ui->lineEdit_hc_path->setText(stub);
    dialog.show();
    QCoreApplication::processEvents();

    QTRY_VERIFY2(!dialog.ui->label_hashcat_status->isHidden(),
                 "a compatible version was not reported");
    QVERIFY2(dialog.ui->label_hashcat_status_icon->width()
                 < dialog.ui->label_hashcat_status->width() / 2,
             "the small icon took half of the status row");
    QVERIFY(dialog.ui->label_hashcat_status->text().contains(release));
    QVERIFY(!dialog.ui->label_hashcat_status_icon->isHidden());
    QVERIFY(!dialog.ui->label_hashcat_status_icon->pixmap().isNull());
    QVERIFY(dialog.ui->label_download->isHidden());
    QCOMPARE(arguments, QStringList{QString(AppConstants::Hashcat::Version)});
}

// A git-describe suffix does not hide the release a build is based on.
void TestSettingsDialog::aVersionSuffixStillComparesAsARelease()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString stub = fakeProgram(directory);
    QVERIFY2(!stub.isEmpty(), "the stand-in executable could not be written");

    SettingsDialog dialog(
        nullptr,
        cannedQuery(normalResult(
            QStringLiteral("v%1-247-g14c14c631").arg(AppConstants::Hashcat::MinimumVersion))));
    dialog.ui->lineEdit_hc_path->setText(stub);
    dialog.show();

    QTRY_VERIFY2(!dialog.ui->label_hashcat_status->isHidden(),
                 "the version of a development build was not reported");
    QVERIFY(dialog.ui->label_hashcat_status->text().contains(
        QString(AppConstants::Hashcat::MinimumVersion)));
    QVERIFY(dialog.ui->label_download->isHidden());
}

// An older release gets a warning icon and the upgrade hint.
void TestSettingsDialog::oldVersionIsNamedAndOffersAnUpgrade()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString stub = fakeProgram(directory);
    QVERIFY2(!stub.isEmpty(), "the stand-in executable could not be written");

    SettingsDialog dialog(nullptr, cannedQuery(normalResult(QStringLiteral("v7.2.5"))));
    dialog.ui->lineEdit_hc_path->setText(stub);
    dialog.show();

    QTRY_VERIFY2(!dialog.ui->label_hashcat_status->isHidden(), "an old version was not reported");
    QVERIFY(dialog.ui->label_hashcat_status->text().contains(QStringLiteral("7.2.5")));
    QVERIFY(dialog.ui->label_hashcat_status->text().contains(
        QString(AppConstants::Hashcat::MinimumVersion)));
    QVERIFY(!dialog.ui->label_hashcat_status_icon->isHidden());
    QVERIFY(!dialog.ui->label_download->isHidden());
}

// An answer this GUI cannot parse must not produce a version warning.
void TestSettingsDialog::anUnparsableVersionKeepsTheStatusHidden()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString stub = fakeProgram(directory);
    QVERIFY2(!stub.isEmpty(), "the stand-in executable could not be written");

    SettingsDialog dialog(nullptr, cannedQuery(normalResult(QStringLiteral("no version here"))));
    // The probe's own signal, not a clock: the verdict is what the row reacts to.
    QSignalSpy answered(&dialog.m_versionProbe, &HashcatVersionProbe::resultReady);
    dialog.ui->lineEdit_hc_path->setText(stub);
    dialog.show();

    QTRY_COMPARE_WITH_TIMEOUT(answered.count(), 1, 5000);
    QVERIFY(dialog.ui->label_hashcat_status->isHidden());
    QVERIFY(dialog.ui->label_hashcat_status_icon->isHidden());
}

// Typing settles on the last path: an answer still on its way for an earlier
// path must not overwrite the verdict of the last one.
void TestSettingsDialog::aSupersededPathDoesNotShowItsVersion()
{
    QTemporaryDir firstDirectory;
    QTemporaryDir secondDirectory;
    QVERIFY(firstDirectory.isValid() && secondDirectory.isValid());
    const QString oldStub = fakeProgram(firstDirectory);
    const QString newStub = fakeProgram(secondDirectory);
    QVERIFY2(!oldStub.isEmpty() && !newStub.isEmpty(), "the stand-ins could not be written");

    const QString release = QString(AppConstants::Hashcat::MinimumVersion);
    QStringList queried;
    auto query = [oldStub, release, &queried](const QString &path, const QStringList &, int,
                                              const HashcatRunner::CancelToken &token) {
        queried << path;
        return QtConcurrent::run([path, oldStub, release, token] {
            if (path == oldStub) {
                // Keep the first answer on its way while the path changes.
                QThread::msleep(400);
            }
            HashcatResult result = normalResult(
                path == oldStub ? QStringLiteral("v7.0.0") : QStringLiteral("v%1").arg(release));
            if (token && token->load()) {
                result.canceled = true;
            }
            return result;
        });
    };

    SettingsDialog dialog(nullptr, query);
    dialog.ui->lineEdit_hc_path->setText(oldStub);
    dialog.show();
    // Wait for the first query to start before superseding it: the debounce
    // alone says nothing about when the timer actually fires on a busy host.
    QTRY_VERIFY2(queried.contains(oldStub), "the first query never started");
    dialog.ui->lineEdit_hc_path->setText(newStub);

    QTRY_VERIFY2(!dialog.ui->label_hashcat_status->isHidden(), "the last path produced no verdict");
    QVERIFY(dialog.ui->label_download->isHidden());
    QVERIFY(!dialog.ui->label_hashcat_status->text().contains(QStringLiteral("7.0.0")));
    QVERIFY(queried.contains(newStub));
}

// A fresh install offers the hashcat PATH already finds. Offering it is not
// storing it: only Save writes the path.
void TestSettingsDialog::detectsHashcatFromPathWhenNoPathConfigured()
{
    const QString stub = TestEnvironment::writeSearchableExecutable(
        QString(AppConstants::Hashcat::ExecutableNames.at(0)));
    QVERIFY2(!stub.isEmpty(), "the executable stub could not be written");

    TestEnvironment::PathGuard guard(QFileInfo(stub).absolutePath().toUtf8());

    SettingsDialog dialog(nullptr, quietQuery());

    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QDir::toNativeSeparators(stub));
    // Looking it up is not a user choice, so Cancel must not leave it behind.
    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath),
             QString());

    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));
    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath),
             QDir::toNativeSeparators(stub));
}

// The lookup only fills an empty field. A path the user chose stays, even
// when another executable is on PATH.
void TestSettingsDialog::doesNotReplaceAConfiguredPath()
{
    const QString configured = QStringLiteral("/user/chosen/hashcat");
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath, configured);

    const QString stub = TestEnvironment::writeSearchableExecutable(
        QString(AppConstants::Hashcat::ExecutableNames.at(0)));
    QVERIFY2(!stub.isEmpty(), "the executable stub could not be written");
    TestEnvironment::PathGuard guard(QFileInfo(stub).absolutePath().toUtf8());

    SettingsDialog dialog(nullptr, quietQuery());

    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), configured);
}

// No executable on PATH: the field stays empty instead of showing a path the
// system cannot start.
void TestSettingsDialog::leavesThePathEmptyWhenHashcatIsNotOnPath()
{
    QTemporaryDir empty;
    QVERIFY(empty.isValid());
    TestEnvironment::PathGuard guard(empty.path().toUtf8());

    SettingsDialog dialog(nullptr, quietQuery());

    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QString());
}

// No stored terminal means no selection - and the dialog explains it instead
// of leaving an empty combo. A selection makes the note go away.
void TestSettingsDialog::terminalStatusFollowsTheCombo()
{
    // Make the selection path deterministic: one terminal this machine
    // really has, so at least one entry is enabled.
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString stub = TestEnvironment::writeSearchableExecutable(
#ifdef Q_OS_WIN
        QStringLiteral("pwsh.exe"),
#else
        QStringLiteral("xterm"),
#endif
        directory.path());
    QVERIFY2(!stub.isEmpty(), "the terminal stub could not be written");
    TestEnvironment::PathGuard guard(directory.path().toUtf8());

    SettingsDialog dialog(nullptr, quietQuery());

    const auto *model = qobject_cast<QStandardItemModel *>(dialog.ui->comboBox_terminal->model());
    QVERIFY(model);
    int selectable = -1;
    for (int row = 0; row < dialog.ui->comboBox_terminal->count(); ++row) {
        if (model->item(row)->isEnabled()) {
            selectable = row;
            break;
        }
    }
    QVERIFY2(selectable >= 0, "the installed terminal was not selectable");

    QCOMPARE(dialog.ui->comboBox_terminal->currentIndex(), -1);
    QVERIFY(!dialog.ui->label_terminal_status->isHidden());

    dialog.ui->comboBox_terminal->setCurrentIndex(selectable);
    QVERIFY2(dialog.ui->label_terminal_status->isHidden(),
             "a selected terminal was reported as missing");

    // A terminal that was configured and is no longer installed is named,
    // not just silently replaced by an empty combo.
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::Terminal,
                                       QStringLiteral("a-terminal-that-is-gone"));
    SettingsDialog missing;
    QCOMPARE(missing.ui->comboBox_terminal->findText(QStringLiteral("a-terminal-that-is-gone")),
             -1);
    QVERIFY(!missing.ui->label_terminal_status->isHidden());
    QVERIFY(missing.ui->label_terminal_status->text().contains(
        QStringLiteral("a-terminal-that-is-gone")));
    QCOMPARE(missing.ui->label_terminal_status->textFormat(), Qt::PlainText);

    // A change that leaves the row invalid sends focus back to the row.
    missing.ui->comboBox_terminal->setCurrentIndex(selectable);
    missing.ui->comboBox_terminal->setCurrentIndex(-1);
    QCOMPARE(missing.focusWidget(), missing.ui->comboBox_terminal);
}

// The combo lists every terminal this platform supports, installed or not,
// and an entry is disabled exactly when that terminal is not installed.
void TestSettingsDialog::terminalComboListsEverySupportedTerminal()
{
    SettingsDialog dialog(nullptr, quietQuery());

    const QStringList offered = TerminalCatalog::offeredTerminals();
    QVERIFY(!offered.isEmpty());
    QCOMPARE(dialog.ui->comboBox_terminal->count(), offered.size());

    const auto *model = qobject_cast<QStandardItemModel *>(dialog.ui->comboBox_terminal->model());
    QVERIFY(model);
    for (int row = 0; row < dialog.ui->comboBox_terminal->count(); ++row) {
        const QString terminal = dialog.ui->comboBox_terminal->itemText(row);
        QCOMPARE(model->item(row)->isEnabled(), TerminalCatalog::isInstalled(terminal));
    }
}

// The situation the listing exists for: no supported terminal at all. Every
// entry is disabled and the note says that none was found, instead of the
// combo being empty.
void TestSettingsDialog::terminalComboExplainsWhenNoneIsInstalled()
{
#ifdef Q_OS_WIN
    QSKIP("Windows always has PowerShell");
#else
    QTemporaryDir empty;
    QVERIFY(empty.isValid());
    TestEnvironment::PathGuard guard(empty.path().toUtf8());

    SettingsDialog dialog(nullptr, quietQuery());

    const auto *model = qobject_cast<QStandardItemModel *>(dialog.ui->comboBox_terminal->model());
    QVERIFY(model);
    for (int row = 0; row < dialog.ui->comboBox_terminal->count(); ++row) {
        QVERIFY2(!model->item(row)->isEnabled(),
                 qPrintable(QStringLiteral("the missing terminal \"%1\" was selectable")
                                .arg(dialog.ui->comboBox_terminal->itemText(row))));
    }

    QVERIFY(!dialog.ui->label_terminal_status->isHidden());
    QCOMPARE(dialog.ui->label_terminal_status->text(),
             TerminalCatalog::noSupportedTerminalMessage());
#endif
}

// A terminal this platform lists but this machine does not have: the entry
// exists but is disabled, so the combo shows no selection and an import names
// the value instead of applying it. A save keeps the configured value.
void TestSettingsDialog::aListedTerminalThatIsNotInstalledIsRefused()
{
    const QStringList offered = TerminalCatalog::offeredTerminals();
    QVERIFY(offered.size() >= 2);

    // One terminal really on PATH, so this is not the "no terminal at all"
    // case; every other offered entry stays missing.
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString stubName = TestEnvironment::programFileName(offered.first());
    QVERIFY2(!TestEnvironment::writeSearchableExecutable(stubName, directory.path()).isEmpty(),
             "the terminal stub could not be written");
    TestEnvironment::PathGuard guard(directory.path().toUtf8());

    QString missing;
    for (const QString &terminal : offered) {
        if (!TerminalCatalog::isInstalled(terminal)) {
            missing = terminal;
            break;
        }
    }
    QVERIFY2(!missing.isEmpty(), "the stripped PATH still installs every terminal");

    SettingsManager::instance().setKey(AppConstants::SettingsKeys::Terminal, missing);
    SettingsDialog dialog(nullptr, quietQuery());

    // Unlike a name the catalog does not know, this one has an entry - and it
    // must still not be selected.
    QVERIFY(dialog.ui->comboBox_terminal->findText(missing) >= 0);
    QCOMPARE(dialog.ui->comboBox_terminal->currentIndex(), -1);
    QVERIFY(!dialog.ui->label_terminal_status->isHidden());
    QVERIFY(dialog.ui->label_terminal_status->text().contains(missing));

    QJsonObject imported;
    imported.insert(QStringLiteral("terminal"), missing);
    const QStringList notes = dialog.applyImportedSettings(imported);
    QCOMPARE(dialog.ui->comboBox_terminal->currentIndex(), -1);
    QCOMPARE(notes.size(), 1);
    QVERIFY2(notes.first().contains(missing), qPrintable(notes.first()));

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));
    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::Terminal),
             missing);
}

// A configured terminal that is not installed shows no selection, but saving
// another setting must not clear it: the value comes back with the terminal.
void TestSettingsDialog::aMissingConfiguredTerminalSurvivesTheSave()
{
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::Terminal,
                                       QStringLiteral("a-terminal-that-is-gone"));

    SettingsDialog dialog(nullptr, quietQuery());
    QCOMPARE(dialog.ui->comboBox_terminal->currentIndex(), -1);

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));

    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::Terminal),
             QStringLiteral("a-terminal-that-is-gone"));
}

// The intentional "none" still saves: an imported empty terminal clears the
// configured one, the preserve guard only covers a missing selection.
void TestSettingsDialog::anImportedEmptyTerminalStillSavesEmpty()
{
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::Terminal,
                                       QStringLiteral("a-terminal-that-is-gone"));

    SettingsDialog dialog(nullptr, quietQuery());
    QJsonObject imported;
    imported.insert(QStringLiteral("terminal"), QString());
    dialog.applyImportedSettings(imported);
    QCOMPARE(dialog.ui->comboBox_terminal->currentIndex(), -1);

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));

    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::Terminal),
             QString());
}

// The dialog button box gives Enter its target: Save is the default button,
// so Enter cannot trigger the Select button.
void TestSettingsDialog::saveIsTheDefaultButton()
{
    SettingsDialog dialog(nullptr, quietQuery());

    QPushButton *save = dialog.findChild<QPushButton *>(QStringLiteral("pushButton_save"));
    QVERIFY(save);
    QVERIFY(save->isDefault());
}

void TestSettingsDialog::mnemonicsAreUnique()
{
    SettingsDialog dialog(nullptr, quietQuery());

    QSet<QChar> seen;
    QStringList duplicates;
    const auto collect = [&seen, &duplicates](const QString &text) {
        const QChar mnemonic = TestEnvironment::mnemonicOf(text);
        if (mnemonic.isNull()) {
            return;
        }
        if (seen.contains(mnemonic)) {
            duplicates << QString(mnemonic);
        } else {
            seen.insert(mnemonic);
        }
    };

    const auto labels = dialog.findChildren<QLabel *>();
    for (const QLabel *label : labels) {
        collect(label->text());
    }
    const auto buttons = dialog.findChildren<QAbstractButton *>();
    for (const QAbstractButton *button : buttons) {
        collect(button->text());
    }

    QVERIFY2(
        duplicates.isEmpty(),
        qPrintable(
            QStringLiteral("duplicate mnemonics: %1").arg(duplicates.join(QStringLiteral(", ")))));
    // A dialog without any mnemonic would make the duplicate check vacuous.
    QVERIFY(seen.size() >= 10);
}

// The export holds the settings the application runs with, so that they can
// be moved to another machine.
void TestSettingsDialog::savedSettingsHoldTheKnownSettings()
{
    auto &settings = SettingsManager::instance();
    settings.setKey(AppConstants::SettingsKeys::HashcatPath,
                    QStringLiteral("/opt/somewhere/hashcat"));
    settings.setKey(AppConstants::SettingsKeys::Terminal, QStringLiteral("kitty"));

    const QJsonObject stored = SettingsDialog::savedSettings();

    QCOMPARE(stored.value(QStringLiteral("hashcatPath")).toString(),
             QStringLiteral("/opt/somewhere/hashcat"));
    QCOMPARE(stored.value(QStringLiteral("terminal")).toString(), QStringLiteral("kitty"));
    QVERIFY(stored.contains(QStringLiteral("useShortParameters")));
    QVERIFY(stored.contains(QStringLiteral("showLaunchCommand")));
    QVERIFY(stored.contains(QStringLiteral("restoreSession")));
    QVERIFY(stored.contains(QStringLiteral("language")));
    QVERIFY(stored.contains(QStringLiteral("colorScheme")));
}

// sync() must not rewrite a file it cannot parse: QSettings would keep only
// the parsed part and report the error after the loss.
void TestSettingsDialog::syncRefusesToOverwriteAMalformedFile()
{
    auto &settings = SettingsManager::instance();
    const QString file = settings.fileName();
    QVERIFY(QDir().mkpath(QFileInfo(file).absolutePath()));

    const QByteArray malformed("[General]\nkeep=old\n\xff\xfe garbage\n");
    QVERIFY(TestEnvironment::writeFile(file, malformed));

    settings.setKey(AppConstants::SettingsKeys::Language, QStringLiteral("de"));
    QString error;
    QVERIFY(!settings.sync(&error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(settings.lastStatus(), QSettings::FormatError);
    QCOMPARE(fileContents(file), malformed);

    settings.discardPending();
    QFile::remove(file);
}

// QSettings tolerates a UTF-8 line it cannot parse and drops it on rewrite;
// the strict check has to refuse such a file even when the reader's cache says
// NoError.
void TestSettingsDialog::syncRefusesAFileWithAnUnparsableLine()
{
    auto &settings = SettingsManager::instance();
    const QString file = settings.fileName();
    QVERIFY(QDir().mkpath(QFileInfo(file).absolutePath()));

    const QByteArray malformed("[General]\nkeep=old\nnot a pair\n");
    QVERIFY(TestEnvironment::writeFile(file, malformed));
    settings.setKey(AppConstants::SettingsKeys::Language, QStringLiteral("de"));
    QString error;
    QVERIFY(!settings.sync(&error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(settings.lastStatus(), QSettings::FormatError);
    QCOMPARE(fileContents(file), malformed);

    settings.discardPending();
    QFile::remove(file);
}

void TestSettingsDialog::iniFileStructureIsChecked()
{
    const QList<QByteArray> valid = {
        QByteArray(),
        QByteArray("\n  \n"),
        QByteArray("[General]\nkey=value\n"),
        QByteArray("; comment\n# other\n\n[%General]\nkey = a=b\n"),
        QByteArray("language=de\npath=/tmp/") + QByteArray("\xC3\xA9") + QByteArray("\n"),
        QByteArray("[General]\r\nkey=value\r\n"),
        QByteArray("\xEF\xBB\xBF[General]\nkey=value\n"),
    };
    for (const QByteArray &contents : valid) {
        QVERIFY2(SettingsManager::isWellFormedIni(contents), contents.constData());
    }

    const QList<QByteArray> invalid = {
        QByteArray("\xff\xfe garbage\n"),
        QByteArray("not a pair\n"),
        QByteArray("=value\n"),
        QByteArray("[General\nkey=value\n"),
        QByteArray("[General]\nbad line\n"),
    };
    for (const QByteArray &contents : invalid) {
        QVERIFY2(!SettingsManager::isWellFormedIni(contents), contents.constData());
    }
}

// The recovery path preserves the malformed file under a backup name, then
// writes the pending values into a fresh file.
void TestSettingsDialog::moveFileAsidePreservesTheFileAndSaves()
{
    auto &settings = SettingsManager::instance();
    const QString file = settings.fileName();
    QVERIFY(QDir().mkpath(QFileInfo(file).absolutePath()));

    const QByteArray malformed("[General]\nkeep=old\n\xff\xfe garbage\n");
    QVERIFY(TestEnvironment::writeFile(file, malformed));
    settings.setKey(AppConstants::SettingsKeys::Language, QStringLiteral("de"));

    QString error;
    QVERIFY(!settings.sync(&error));
    QString backup;
    QVERIFY2(settings.moveFileAside(&backup, &error), qPrintable(error));
    QCOMPARE(fileContents(backup), malformed);
    QVERIFY(!QFile::exists(file));

    QVERIFY2(settings.sync(&error), qPrintable(error));
    QVERIFY(QFile::exists(file));
    QCOMPARE(settings.getKey<QString>(AppConstants::SettingsKeys::Language), QStringLiteral("de"));

    settings.setKey(AppConstants::SettingsKeys::Language, QString());
    QVERIFY(settings.sync(&error));
    QFile::remove(file);
    QFile::remove(backup);
}

// A failed save keeps the values the application already runs with: the
// dialog's unsaved values are dropped, not left in the in-memory settings.
void TestSettingsDialog::aFailedSaveKeepsTheStoredValues()
{
    auto &settings = SettingsManager::instance();
    const QString file = settings.fileName();
    QVERIFY(QDir().mkpath(QFileInfo(file).absolutePath()));
    settings.setKey(AppConstants::SettingsKeys::Language, QStringLiteral("xx"));
    QString error;
    QVERIFY(settings.sync(&error));

    // Values only exist while pending; a discard restores the stored one.
    settings.setKey(AppConstants::SettingsKeys::Language, QStringLiteral("de"));
    settings.discardPending();
    QCOMPARE(settings.getKey<QString>(AppConstants::SettingsKeys::Language), QStringLiteral("xx"));

    const QByteArray malformed("[General]\nkeep=old\n\xff\xfe garbage\n");
    QVERIFY(TestEnvironment::writeFile(file, malformed));

    SettingsDialog dialog(nullptr, quietQuery());
    const int de = dialog.ui->comboBox_language->findData(QStringLiteral("de"));
    QVERIFY(de >= 0);
    dialog.ui->comboBox_language->setCurrentIndex(de);

    QTimer timer;
    timer.setInterval(20);
    QObject::connect(&timer, &QTimer::timeout, &timer, [] {
        if (QWidget *modal = QApplication::activeModalWidget()) {
            // Closing keeps the file; closing the restart note ends the flow.
            modal->close();
        }
    });
    timer.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));
    timer.stop();

    QCOMPARE(int(dialog.result()), int(QDialog::Rejected));
    // The unsaved value did not survive the failed save.
    QVERIFY(settings.getKey<QString>(AppConstants::SettingsKeys::Language) != QStringLiteral("de"));
    QCOMPARE(fileContents(file), malformed);

    QFile::remove(file);
    settings.setKey(AppConstants::SettingsKeys::Language, QString());
    QVERIFY(settings.sync(&error));
    QFile::remove(file);
}

// Choosing the move-aside action renames the malformed file, saves the
// dialog's values and accepts.
void TestSettingsDialog::aMalformedSaveOffersToMoveTheFileAside()
{
    auto &settings = SettingsManager::instance();
    const QString file = settings.fileName();
    QVERIFY(QDir().mkpath(QFileInfo(file).absolutePath()));

    const QByteArray malformed("[General]\nkeep=old\n\xff\xfe garbage\n");
    QVERIFY(TestEnvironment::writeFile(file, malformed));

    SettingsDialog dialog(nullptr, quietQuery());
    const int de = dialog.ui->comboBox_language->findData(QStringLiteral("de"));
    QVERIFY(de >= 0);
    dialog.ui->comboBox_language->setCurrentIndex(de);

    QTimer timer;
    timer.setInterval(20);
    QObject::connect(&timer, &QTimer::timeout, &timer, [] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box) {
            return;
        }
        const QList<QAbstractButton *> buttons = box->buttons();
        for (QAbstractButton *button : buttons) {
            QString text = button->text();
            text.remove(QLatin1Char('&'));
            if (text.contains(QStringLiteral("Move file aside and save"))) {
                button->click();
                return;
            }
        }
        // The moved-to information and the restart note.
        box->close();
    });
    timer.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));
    timer.stop();

    QCOMPARE(int(dialog.result()), int(QDialog::Accepted));
    const QString backup = file + QStringLiteral(".bak");
    QVERIFY(QFile::exists(backup));
    QCOMPARE(fileContents(backup), malformed);
    QVERIFY(QFile::exists(file));
    QCOMPARE(settings.getKey<QString>(AppConstants::SettingsKeys::Language), QStringLiteral("de"));

    settings.setKey(AppConstants::SettingsKeys::Language, QString());
    QString error;
    QVERIFY(settings.sync(&error));
    QFile::remove(file);
    QFile::remove(backup);
}

// Every key of the table reaches the export. Adding a setting means adding an
// entry there; the export has to follow it, not a second list.
void TestSettingsDialog::savedSettingsCoverEveryKnownKey()
{
    QStringList exportedKeys = SettingsDialog::savedSettings().keys();
    exportedKeys.sort();

    QStringList knownKeys;
    for (const AppConstants::SettingsKeys::Entry &entry : AppConstants::SettingsKeys::All) {
        knownKeys << QString(entry.key);
    }
    knownKeys.sort();

    QCOMPARE(exportedKeys, knownKeys);
}

// Every key of the table is checked against its type before it is applied: a
// file that gives all of them a value of the wrong type names all of them.
void TestSettingsDialog::everyKnownKeyIsTypeChecked()
{
    QJsonObject stored;
    for (const AppConstants::SettingsKeys::Entry &entry : AppConstants::SettingsKeys::All) {
        const QJsonValue wrong = entry.type == AppConstants::SettingsKeys::Type::Boolean
                                     ? QJsonValue(QStringLiteral("true"))
                                     : QJsonValue(true);
        stored.insert(QString(entry.key), wrong);
    }

    SettingsDialog dialog(nullptr, quietQuery());
    const QStringList notes = dialog.applyImportedSettings(stored);

    QCOMPARE(notes.size(), 1);
    for (const AppConstants::SettingsKeys::Entry &entry : AppConstants::SettingsKeys::All) {
        QVERIFY2(notes.first().contains(QString(entry.key)), qPrintable(notes.first()));
    }
}

// Every key of the table reaches the dialog. A key that is in the table but
// has no apply code would be exported, counted as known - so it would never
// be named - and never applied: it would disappear without a word.
void TestSettingsDialog::everyKnownKeyIsApplied()
{
    for (const AppConstants::SettingsKeys::Entry &entry : AppConstants::SettingsKeys::All) {
        SettingsDialog dialog(nullptr, quietQuery());

        const QJsonValue value = importableValue(entry.key, *dialog.ui);
        QVERIFY2(!value.isUndefined(),
                 qPrintable(QStringLiteral("no value for the setting %1").arg(QString(entry.key))));

        QJsonObject stored;
        stored.insert(QString(entry.key), value);

        const QStringList notes = dialog.applyImportedSettings(stored);

        // The value reached the dialog, or the import named the value it could
        // not use here. A key that is neither was never looked at.
        const bool applied = dialogShows(*dialog.ui, entry.key, value);
        QVERIFY2(applied || !notes.isEmpty(),
                 qPrintable(QStringLiteral("the setting %1 was neither applied nor named")
                                .arg(QString(entry.key))));
    }
}

// A path of another machine is the normal case of an import. It is applied,
// so that the user can correct it in the dialog, and named, so that the
// missing file is not a surprise when hashcat is started.
void TestSettingsDialog::theImportedHashcatPathIsNamedWhenItIsMissing()
{
    const QString missing = QStringLiteral("/opt/somewhere/hashcat");

    QJsonObject stored;
    stored.insert(QStringLiteral("hashcatPath"), missing);

    SettingsDialog dialog(nullptr, quietQuery());
    const QStringList notes = dialog.applyImportedSettings(stored);

    // The path is in the dialog, where the user can correct it...
    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), missing);
    // ... and the import says that it is not here.
    QCOMPARE(notes.size(), 1);
    QVERIFY2(notes.first().contains(missing), qPrintable(notes.first()));
}

// The import fills the dialog with the settings of a file. They are not
// applied before the user saves them.
void TestSettingsDialog::importSettingsFillsTheDialog()
{
    QJsonObject stored;
    stored.insert(QStringLiteral("hashcatPath"), QStringLiteral("/imported/hashcat"));
    stored.insert(QStringLiteral("useShortParameters"), true);
    stored.insert(QStringLiteral("restoreSession"), false);
    stored.insert(QStringLiteral("language"), QStringLiteral("de"));

    SettingsDialog dialog(nullptr, quietQuery());
    dialog.applyImportedSettings(stored);

    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QStringLiteral("/imported/hashcat"));
    QCOMPARE(dialog.ui->checkBox_use_short_parameters->isChecked(), true);
    QCOMPARE(dialog.ui->checkBox_restore_session->isChecked(), false);
    QCOMPARE(dialog.ui->comboBox_language->currentData().toString(), QStringLiteral("de"));
    // The imported values are not applied before the user saves them.
    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::HashcatPath),
             QString());
}

// An empty value is a value too: the system default for the language and the
// color scheme, and "no terminal" for the terminal. A file that says so has to
// be taken at its word.
void TestSettingsDialog::importSettingsAppliesEmptyValues()
{
    QJsonObject stored;
    stored.insert(QStringLiteral("hashcatPath"), QString());
    stored.insert(QStringLiteral("terminal"), QString());
    stored.insert(QStringLiteral("language"), QString());
    stored.insert(QStringLiteral("colorScheme"), QString());

    SettingsDialog dialog(nullptr, quietQuery());
    // The dialog shows something else, so that the import has to change it.
    dialog.ui->lineEdit_hc_path->setText(QStringLiteral("/before/hashcat"));
    if (dialog.ui->comboBox_terminal->count() > 0) {
        dialog.ui->comboBox_terminal->setCurrentIndex(0);
    }
    dialog.ui->comboBox_language->setCurrentIndex(
        dialog.ui->comboBox_language->findData(QStringLiteral("de")));
    dialog.ui->comboBox_color_scheme->setCurrentIndex(
        dialog.ui->comboBox_color_scheme->findData(QStringLiteral("dark")));

    dialog.applyImportedSettings(stored);

    // The empty values took the place of the ones that were there. The
    // terminal combo has no empty entry; no selection is how it shows "none".
    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QString());
    QCOMPARE(dialog.ui->comboBox_terminal->currentIndex(), -1);
    QCOMPARE(dialog.ui->comboBox_language->currentData().toString(), QString());
    QCOMPARE(dialog.ui->comboBox_color_scheme->currentData().toString(), QString());
}

// The color scheme is stored as the value of the combo entry, and the
// dialog follows the setting.
void TestSettingsDialog::colorSchemeFollowsTheSetting()
{
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::ColorScheme,
                                       QStringLiteral("dark"));

    SettingsDialog dialog(nullptr, quietQuery());
    QCOMPARE(dialog.ui->comboBox_color_scheme->currentData().toString(), QStringLiteral("dark"));

    const int lightIndex = dialog.ui->comboBox_color_scheme->findData(QStringLiteral("light"));
    QVERIFY(lightIndex >= 0);
    dialog.ui->comboBox_color_scheme->setCurrentIndex(lightIndex);

    TestEnvironment::ModalRecorder recorder;
    recorder.start();
    QVERIFY(QMetaObject::invokeMethod(&dialog, "saveClicked"));

    QCOMPARE(SettingsManager::instance().getKey<QString>(AppConstants::SettingsKeys::ColorScheme),
             QStringLiteral("light"));

    // The combo explains that not every platform offers both appearances.
    QVERIFY(!dialog.ui->comboBox_color_scheme->toolTip().isEmpty());
}

// The dialog sizes itself to its content.
void TestSettingsDialog::fitsItsContent()
{
    SettingsDialog dialog(nullptr, quietQuery());
    dialog.show();
    QCoreApplication::processEvents();

    QCOMPARE(dialog.size(), dialog.sizeHint());

    QVERIFY(dialog.minimumSize() != dialog.maximumSize());
}

void TestSettingsDialog::groupBoxesShareOneTitleAlignment()
{
    SettingsDialog dialog(nullptr, quietQuery());

    TestEnvironment::checkGroupBoxTitleAlignment(&dialog);
}

// A key this version does not know - the file was made by another version, or
// it was edited by hand - is named in the notes, and the keys that are known
// are applied all the same.
void TestSettingsDialog::importSettingsNamesTheUnknownKeys()
{
    QJsonObject stored;
    stored.insert(QStringLiteral("hashcatPath"), QStringLiteral("/imported/hashcat"));
    stored.insert(QStringLiteral("aKeyFromTheFuture"), QStringLiteral("something"));
    stored.insert(QStringLiteral("anotherOne"), QStringLiteral("something else"));

    SettingsDialog dialog(nullptr, quietQuery());
    const QStringList notes = dialog.applyImportedSettings(stored);

    // The known key was applied...
    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QStringLiteral("/imported/hashcat"));
    // ... and the unknown ones are named in one sentence. The path is not on
    // this computer either, and that has a note of its own.
    QStringList unknownNotes;
    for (const QString &note : notes) {
        if (note.contains(QStringLiteral("aKeyFromTheFuture"))) {
            unknownNotes << note;
        }
    }
    QCOMPARE(unknownNotes.size(), 1);
    QVERIFY(unknownNotes.first().contains(QStringLiteral("anotherOne")));
}

// A value of the wrong type cannot be applied; it is reported, and the
// setting keeps what it has.
void TestSettingsDialog::importSettingsDoesNotApplyAValueOfTheWrongType()
{
    QJsonObject stored;
    // A check box wants a boolean, a text field and a combo a string.
    stored.insert(QStringLiteral("useShortParameters"), QStringLiteral("invalidString"));
    stored.insert(QStringLiteral("hashcatPath"), 42);
    stored.insert(QStringLiteral("terminal"), 42);

    SettingsDialog dialog(nullptr, quietQuery());
    dialog.ui->checkBox_use_short_parameters->setChecked(true);
    dialog.ui->lineEdit_hc_path->setText(QStringLiteral("/before/hashcat"));

    const QStringList notes = dialog.applyImportedSettings(stored);

    // The settings keep the values they had.
    QCOMPARE(dialog.ui->checkBox_use_short_parameters->isChecked(), true);
    QCOMPARE(dialog.ui->lineEdit_hc_path->text(), QStringLiteral("/before/hashcat"));

    // ... and the values that were not applied are named.
    QCOMPARE(notes.size(), 1);
    QVERIFY(notes.first().contains(QStringLiteral("useShortParameters")));
    QVERIFY(notes.first().contains(QStringLiteral("hashcatPath")));
    QVERIFY(notes.first().contains(QStringLiteral("terminal")));
}

// The INI backend returns canonical strings in a fresh process, so those must
// stay valid; a hand-edited value like "no" must not become true.
void TestSettingsDialog::wrongTypedSettingFallsBackToDefault()
{
    auto &settings = SettingsManager::instance();
    settings.setKey(QString(AppConstants::SettingsKeys::UseShortParameters),
                    QStringLiteral("true"));
    QCOMPARE(settings.getKey<bool>(AppConstants::SettingsKeys::UseShortParameters, false), true);
    settings.setKey(QString(AppConstants::SettingsKeys::RestoreSession), QStringLiteral("false"));
    QCOMPARE(settings.getKey<bool>(AppConstants::SettingsKeys::RestoreSession, true), false);

    settings.setKey(QString(AppConstants::SettingsKeys::UseShortParameters), QStringLiteral("no"));
    settings.setKey(QString(AppConstants::SettingsKeys::HashcatPath), false);

    QCOMPARE(settings.getKey<bool>(AppConstants::SettingsKeys::UseShortParameters, true), true);
    QCOMPARE(settings.getKey<QString>(AppConstants::SettingsKeys::HashcatPath,
                                      QStringLiteral("fallback")),
             QStringLiteral("fallback"));
}

// A status message that wraps needs the height of every line: the dialog
// grows instead of clipping the text at the top and bottom.
void TestSettingsDialog::aWrappedStatusMessageIsNotClipped()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString stub = fakeProgram(directory);
    QVERIFY2(!stub.isEmpty(), "the stand-in executable could not be written");

    SettingsDialog dialog(nullptr, cannedQuery(normalResult(QStringLiteral("v7.2.5"))));
    dialog.ui->lineEdit_hc_path->setText(stub);
    dialog.show();

    auto *label = dialog.ui->label_hashcat_status;
    QTRY_VERIFY2(!label->isHidden(), "the version verdict did not appear");
    QTRY_VERIFY2(label->height() >= label->heightForWidth(label->width()),
                 "the wrapped status message was clipped");
}

// A one-line verdict growing into a wrapped one must add the height too.
void TestSettingsDialog::aWrappedStatusAfterAOneLineVerdictIsNotClipped()
{
    QTemporaryDir firstDirectory;
    QTemporaryDir secondDirectory;
    QVERIFY(firstDirectory.isValid() && secondDirectory.isValid());
    const QString oldStub = fakeProgram(firstDirectory);
    const QString newStub = fakeProgram(secondDirectory);
    QVERIFY2(!oldStub.isEmpty() && !newStub.isEmpty(), "the stand-ins could not be written");

    const QString release = QString(AppConstants::Hashcat::MinimumVersion);
    auto query = [oldStub, release](const QString &path, const QStringList &, int,
                                    const HashcatRunner::CancelToken &) {
        return QtConcurrent::run([path, oldStub, release] {
            return normalResult(path == oldStub ? QStringLiteral("v7.2.5")
                                                : QStringLiteral("v%1").arg(release));
        });
    };

    SettingsDialog dialog(nullptr, query);
    auto *label = dialog.ui->label_hashcat_status;
    QFont large = label->font();
    large.setPointSize(large.pointSize() + 20);
    label->setFont(large);
    // Keep the dialog narrower than the unwrapped text, so the warning wraps.
    dialog.setMaximumWidth(420);

    dialog.ui->lineEdit_hc_path->setText(newStub);
    dialog.show();
    QTRY_VERIFY2(!label->isHidden(), "the one-line verdict did not appear");

    dialog.ui->lineEdit_hc_path->setText(oldStub);
    QTRY_VERIFY2(label->text().contains(QStringLiteral("7.2.5")), "the old verdict did not appear");
    QVERIFY2(label->height() >= label->heightForWidth(label->width()),
             "the wrapped status message was clipped");
}

int main(int argc, char *argv[])
{
    TestSettingsDialog test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/true);
}

#include "tst_settingsdialog.moc"
