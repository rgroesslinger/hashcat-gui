/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "appconstants.h"
#include "commandcontroller.h"
#include "hashtypecontroller.h"
#include "sessioncontroller.h"
#include "settingsmanager.h"
#include "statewidgets.h"
#include "testenvironment.h"
#include "ui_mainwindow.h"

#include <QComboBox>
#include <QJsonObject>
#include <QLineEdit>
#include <QMainWindow>
#include <QSpinBox>

#include <memory>

// The controller APIs without a MainWindow: the command debounce and bulk
// guard, the pending session hash type, and the session reset.
class TestControllers : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        TestEnvironment::resetSettings();
    }

    void commandControllerDebouncesTextEdits();
    void commandControllerSilenceSuppressesRebuilds();
    void hashTypeControllerQueuesASessionType();
    void hashTypeToolTipEscapesRichTextPath();
    void aUserSelectionClearsThePendingHashType();
    void editingFinishedWithoutAnEditorIsSafe();
    void sessionControllerResetsToCapturedDefaults();

private:
    struct Form {
        QMainWindow window;
        Ui::MainWindow ui;
        StateWidgetLists widgets;
        std::unique_ptr<CommandController> command;
        std::unique_ptr<HashTypeController> hashTypes;
        std::unique_ptr<SessionController> session;

        Form() : ui{}
        {
            ui.setupUi(&window);
            ui.comboBox_attack->addItem(QStringLiteral("Straight"),
                                        static_cast<int>(AttackMode::Straight));
            widgets = collectStateWidgets(&window);

            command = std::make_unique<CommandController>(ui, widgets);
            hashTypes = std::make_unique<HashTypeController>(ui, *command);
            session = std::make_unique<SessionController>(ui, widgets, *command, *hashTypes);
            session->captureDefaults();
        }
    };
};

void TestControllers::commandControllerDebouncesTextEdits()
{
    Form form;
    const int before = form.command->rebuildCount();

    form.ui.lineEdit_session->setText(QStringLiteral("job"));
    QCOMPARE(form.command->rebuildCount(), before);
    QTRY_COMPARE_WITH_TIMEOUT(form.command->rebuildCount(), before + 1,
                              AppConstants::Hashcat::CommandPreviewDebounceMs * 4);
    QCOMPARE(form.command->collectOptions().session, QStringLiteral("job"));
}

void TestControllers::commandControllerSilenceSuppressesRebuilds()
{
    Form form;
    const int before = form.command->rebuildCount();

    {
        const CommandController::Silence silence(*form.command);
        form.ui.lineEdit_session->setText(QStringLiteral("bulk"));
        form.ui.checkBox_force->setChecked(true);
    }

    QCOMPARE(form.command->rebuildCount(), before);
    form.command->rebuild();
    QCOMPARE(form.command->rebuildCount(), before + 1);
}

void TestControllers::hashTypeControllerQueuesASessionType()
{
    Form form;

    form.ui.comboBox_hash_type->addItem(QStringLiteral("Auto-detect"),
                                        AppConstants::Hashcat::AutoDetectHashType);
    form.ui.comboBox_hash_type->addItem(QStringLiteral("NTLM"), 1000);

    QJsonObject values;
    values.insert(QStringLiteral("comboBox_hash_type"), 1000);
    QCOMPARE(form.hashTypes->restoreFromSession(values), QString());
    QVERIFY(form.hashTypes->hasPending());

    QCOMPARE(form.hashTypes->applyPending(AppConstants::Hashcat::AutoDetectHashType, true),
             QString());
    QCOMPARE(form.ui.comboBox_hash_type->currentData().toInt(), 1000);
    QVERIFY(!form.hashTypes->hasPending());
}

void TestControllers::hashTypeToolTipEscapesRichTextPath()
{
    Form form;

    // Markup-looking paths must be escaped: QToolTip renders rich text when Qt detects it.
    SettingsManager::instance().setKey(AppConstants::SettingsKeys::HashcatPath,
                                       QStringLiteral("<b>/hashcat"));
    form.hashTypes->reload(QStringLiteral("File"), QStringLiteral("Settings"));

    const QString tooltip = form.ui.comboBox_hash_type->toolTip();
    QVERIFY(tooltip.contains(QStringLiteral("&lt;b&gt;")));
    QVERIFY(tooltip.contains(QStringLiteral("/hashcat")));
    QVERIFY(!tooltip.contains(QStringLiteral("<b>")));
}

void TestControllers::aUserSelectionClearsThePendingHashType()
{
    Form form;
    form.ui.comboBox_hash_type->addItem(QStringLiteral("Auto-detect"),
                                        AppConstants::Hashcat::AutoDetectHashType);
    form.ui.comboBox_hash_type->addItem(QStringLiteral("NTLM"), 1000);

    QJsonObject values;
    values.insert(QStringLiteral("comboBox_hash_type"), 1000);
    QCOMPARE(form.hashTypes->restoreFromSession(values), QString());
    QVERIFY(form.hashTypes->hasPending());

    emit form.ui.comboBox_hash_type->activated(1);
    QVERIFY(!form.hashTypes->hasPending());
}

void TestControllers::editingFinishedWithoutAnEditorIsSafe()
{
    Form form;
    form.ui.comboBox_hash_type->addItem(QStringLiteral("0 | MD5"), 0);
    form.ui.comboBox_hash_type->setEditable(false);
    const int before = form.ui.comboBox_hash_type->currentIndex();
    // No editor means nothing to commit: the selection stays what it was.
    form.hashTypes->editingFinished();
    QCOMPARE(form.ui.comboBox_hash_type->currentIndex(), before);
    QVERIFY(!form.hashTypes->hasPending());
}

void TestControllers::sessionControllerResetsToCapturedDefaults()
{
    Form form;
    form.ui.spinBox_runtime->setValue(42);
    const int before = form.command->rebuildCount();

    QVERIFY(form.session->resetToDefaults());
    QCOMPARE(form.ui.spinBox_runtime->value(), AppConstants::Defaults::Runtime);
    QVERIFY(!form.hashTypes->hasPending());
    QCOMPARE(form.command->rebuildCount(), before + 1);
}

int main(int argc, char *argv[])
{
    TestControllers test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/true);
}

#include "tst_controllers.moc"
