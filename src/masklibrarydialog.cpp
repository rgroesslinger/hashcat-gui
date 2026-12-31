/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "masklibrarydialog.h"

#include "appconstants.h"
#include "commandbuilder.h"
#include "commandpreview.h"
#include "dialogutils.h"
#include "maskbuilderpanel.h"
#include "masktemplatepanel.h"
#include "textutils.h"
#include "usermasklibrary.h"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

namespace
{
QString jsonFileFilter()
{
    return QCoreApplication::translate("MaskLibraryDialog", "JSON Files (*.json)");
}

QString hexGuidance(AttackMode mode)
{
    if (mode == AttackMode::TokenMask) {
        return QCoreApplication::translate(
            "MaskLibraryDialog",
            "With “Charset is hex” (--hex-charset) checked, literal charset values are read as "
            "pairs of hexadecimal digits; mask positions are still read byte by byte.");
    }
    return QCoreApplication::translate(
        "MaskLibraryDialog",
        "With “Charset is hex” (--hex-charset) checked, literal mask text is read as pairs of "
        "hexadecimal digits, one byte each; ?x charset tokens keep their meaning.");
}

// Grows to its document so the enclosing scroll area owns scrolling.
class RichTextBrowser : public QTextBrowser
{
public:
    using QTextBrowser::QTextBrowser;

    void syncHeight()
    {
        const int needed = qCeil(document()->size().height()) + (2 * frameWidth());
        if (minimumHeight() != needed) {
            setMinimumHeight(needed);
        }
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QTextBrowser::resizeEvent(event);
        syncHeight();
    }
};

QTextBrowser *makeBrowser(QWidget *parent)
{
    auto *browser = new RichTextBrowser(parent);
    browser->setReadOnly(true);
    browser->setOpenExternalLinks(true);
    browser->setFrameShape(QFrame::NoFrame);
    browser->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    browser->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    browser->document()->setDefaultStyleSheet(
        QStringLiteral("p { margin-top: 4px; margin-bottom: 8px; }"
                       "pre { background-color: palette(alternate-base); }"));
    QObject::connect(browser->document(), &QTextDocument::contentsChanged, browser,
                     [browser] { browser->syncHeight(); });
    return browser;
}

QString fallbackCommandPreview(const MaskLibrary::Preset &preset, bool hexCharset)
{
    HashcatOptions options;
    options.attackMode = AttackMode::BruteForce;
    options.hexCharset = hexCharset;
    MaskLibrary::applyPresetToOptions(preset, options);
    return CommandPreview::format(QString(), CommandBuilder::build(options),
                                  CommandPreview::Dialect::Posix);
}
} // namespace

MaskLibraryDialog::MaskLibraryDialog(
    AttackMode mode, bool hexCharset, const MaskLibrary::Preset &current, MaskLibraryStore *store,
    QWidget *parent, const QString &seedNote,
    std::function<QString(const MaskLibrary::Preset &)> commandPreviewProvider)
    : QDialog(parent), m_hexCharset(hexCharset), m_store(store),
      m_commandPreviewProvider(
          commandPreviewProvider
              ? std::move(commandPreviewProvider)
              : [hexCharset](const MaskLibrary::Preset
                                 &preset) { return fallbackCommandPreview(preset, hexCharset); }),
      m_tabs(new QTabWidget(this))
{
    setWindowTitle(tr("Mask library"));

    setupReferenceTab(mode);
    if (mode == AttackMode::BruteForce) {
        setupTemplateTab();
        setupBuilderTab(current, seedNote);
    }
    setupGuideTab(mode);
    if (m_templatePanel != nullptr) {
        // Templates are the primary entry point in the one mode offering them.
        m_tabs->setCurrentWidget(m_templatePanel);
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    if (m_templatePanel == nullptr) {
        auto *modeNote =
            new QLabel(tr("Templates and the builder are available in Brute-force mode."), this);
        modeNote->setObjectName(QStringLiteral("label_mode_note"));
        modeNote->setWordWrap(true);
        layout->addWidget(modeNote);
    }
    layout->addWidget(m_tabs);
    layout->addWidget(buttons);

    refreshStore();

    // Start large enough for the tallest tab, but never exceed the screen.
    const QSize floor(760, 680);
    QSize cap = floor;
    if (const QScreen *scr = screen()) {
        cap = scr->availableGeometry().size()
              - QSize(AppConstants::Presentation::ScreenMarginWidth,
                      AppConstants::Presentation::ScreenMarginHeight);
    }
    resize(minimumSizeHint().expandedTo(floor).boundedTo(cap));
}

void MaskLibraryDialog::setupReferenceTab(AttackMode mode)
{
    auto *page = new QWidget(m_tabs);
    page->setObjectName(QStringLiteral("tab_reference"));
    auto *layout = new QVBoxLayout(page);

    // Like the guide: a small window must not clip the notes.
    auto *scroll = new QScrollArea(page);
    scroll->setObjectName(QStringLiteral("scrollArea_reference"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    auto *contentLayout = new QVBoxLayout(content);

    auto *reference = makeBrowser(content);
    reference->setObjectName(QStringLiteral("textBrowser_reference"));
    reference->setHtml(QStringLiteral("<pre>%1</pre><p>%2</p><p>%3</p>")
                           .arg(MaskLibrary::charsetReference().toHtmlEscaped(),
                                escapeRichText(MaskLibrary::charsetNotes(mode)),
                                escapeRichText(hexGuidance(mode))));
    contentLayout->addWidget(reference);

    contentLayout->addStretch();
    scroll->setWidget(content);
    layout->addWidget(scroll);
    m_tabs->addTab(page, tr("Charset reference"));
}

void MaskLibraryDialog::setupTemplateTab()
{
    m_templatePanel =
        new MaskTemplatePanel(m_hexCharset, m_store, m_commandPreviewProvider, m_tabs);
    connect(m_templatePanel, &MaskTemplatePanel::applyRequested, this,
            &MaskLibraryDialog::applyTemplate);
    connect(m_templatePanel, &MaskTemplatePanel::editRequested, this,
            &MaskLibraryDialog::editTemplate);
    connect(m_templatePanel, &MaskTemplatePanel::renameRequested, this,
            &MaskLibraryDialog::renameSelectedTemplate);
    connect(m_templatePanel, &MaskTemplatePanel::deleteRequested, this,
            &MaskLibraryDialog::deleteSelectedTemplate);
    connect(m_templatePanel, &MaskTemplatePanel::importRequested, this,
            &MaskLibraryDialog::importLibrary);
    connect(m_templatePanel, &MaskTemplatePanel::exportRequested, this,
            &MaskLibraryDialog::exportLibrary);
    m_tabs->addTab(m_templatePanel, tr("Templates"));
}

void MaskLibraryDialog::setupBuilderTab(const MaskLibrary::Preset &current, const QString &seedNote)
{
    m_builderPanel = new MaskBuilderPanel(
        m_hexCharset, current, [this] { return hashcatPath(); }, m_commandPreviewProvider, m_tabs,
        seedNote);
    connect(m_builderPanel, &MaskBuilderPanel::applyRequested, this, &MaskLibraryDialog::apply);
    connect(m_builderPanel, &MaskBuilderPanel::saveRequested, this,
            &MaskLibraryDialog::saveBuilderTemplate);
    m_tabs->addTab(m_builderPanel, tr("Builder"));
}

void MaskLibraryDialog::setupGuideTab(AttackMode mode)
{
    auto *page = new QWidget(m_tabs);
    page->setObjectName(QStringLiteral("tab_guide"));
    auto *layout = new QVBoxLayout(page);
    auto *guide = makeBrowser(page);
    guide->setObjectName(QStringLiteral("textBrowser_guide"));
    QString html =
        tr("<p><b>Custom charsets</b><br>"
           "Fill and check up to eight charset rows and write ?1–?8 in the mask. A value "
           "that names an existing file is read as a charset file (.hcchr), whose bytes "
           "matter; anything else is inline text read as charset characters. Built-in "
           "and custom tokens mix in one mask, for example ?l?l?1?1 with row 1 set to "
           "0123456789. In Token Mask each charset holds whole tokens, one per line in "
           "a file.</p>"
           "<p>Example: a file vowels.hcchr holding the single line <code>aeiou</code>, "
           "chosen for row 1, makes ?1 stand for any vowel.</p>"
           "<p><b>Mask files</b><br>"
           "A mask value that names an existing file is read as a mask file (.hcmask): "
           "one mask per line, optionally with comma-separated charset prefixes. Lines "
           "starting with # are comments, and a backslash escapes the next character. "
           "hashcat refuses a mask file together with custom charsets emitted on the "
           "command line (-1 through -8), and Token Mask does not read one. An example "
           ".hcmask file:</p>"
           "<pre># one mask per line\n"
           "?d?d?d?d\n"
           "Pass?d?d\n"
           "# charsets first, then the mask that uses them as ?1, ?2, …\n"
           "?l,?u,?1?2?1?d</pre>"
           "<p><b>Token Mask overrides</b><br>"
           "The Token Mask feed’s c1= through c8= settings override the native -1 "
           "through -8 charsets.</p>"
           "<p><b>Charset is hex</b><br>%1</p>"
           "<p><b>Incrementing</b><br>"
           "-i grows the mask from its minimum to its maximum length, --increment-min "
           "and --increment-max set the bounds, and -ii grows it from the right "
           "instead.</p>")
            .arg(hexGuidance(mode));
    if (mode == AttackMode::BruteForce) {
        html += tr("<p><b>Saved templates</b><br>"
                   "Your own templates are kept in a mask library file next to the session, so "
                   "they survive a restart. The builder saves the current mask, charsets and "
                   "increment settings as one entry; the Templates tab can rename, delete, import "
                   "and export them.</p>");
    }
    html += tr(R"(<p><a href="%1" title="%1">hashcat mask attack documentation</a></p>)")
                .arg(QString(AppConstants::Urls::HashcatMaskAttack));
    guide->setHtml(html);

    // The guide is longer than the dialog on small screens; without a scroll
    // area its end would only be reachable by growing the window.
    auto *scroll = new QScrollArea(page);
    scroll->setObjectName(QStringLiteral("scrollArea_guide"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->addWidget(guide);
    scroll->setWidget(content);
    layout->addWidget(scroll);

    m_tabs->addTab(page, tr("Guide"));
}

bool MaskLibraryDialog::canEditStore() const
{
    return m_store != nullptr && !m_store->isReadOnly();
}

QString MaskLibraryDialog::hashcatPath() const
{
    return m_store != nullptr ? m_store->hashcatPath() : QString();
}

void MaskLibraryDialog::refreshStore()
{
    if (m_templatePanel != nullptr) {
        m_templatePanel->refresh();
    }
    if (m_builderPanel != nullptr) {
        m_builderPanel->setStoreEditable(canEditStore());
        m_builderPanel->setStoreNote(m_store != nullptr ? m_store->note() : QString());
        m_builderPanel->updateAll();
    }
}

bool MaskLibraryDialog::confirmDiscardChanges()
{
    return m_builderPanel == nullptr || m_builderPanel->confirmDiscardChanges();
}

void MaskLibraryDialog::reject()
{
    if (m_skipDirtyConfirm || confirmDiscardChanges()) {
        QDialog::reject();
    }
}

void MaskLibraryDialog::closeEvent(QCloseEvent *event)
{
    if (!confirmDiscardChanges()) {
        event->ignore();
        return;
    }
    m_skipDirtyConfirm = true;
    QDialog::closeEvent(event);
    m_skipDirtyConfirm = false;
}

void MaskLibraryDialog::apply(const MaskLibrary::Preset &preset)
{
    // Defense in depth: the panels already disable Apply under hex mode.
    if (m_hexCharset) {
        return;
    }
    emit applyRequested(preset);
    accept();
}

void MaskLibraryDialog::applyTemplate(const MaskLibrary::Template &entry)
{
    const MaskLibrary::ValidationOptions options = MaskLibrary::validationOptions(
        AttackMode::BruteForce, false, hashcatPath(), /*literalMaskOnly=*/true);
    const MaskLibrary::ValidationResult validation = MaskLibrary::validatePreset(entry, options);
    if (!validation.ok()) {
        showPlainMessage(this, QMessageBox::Warning, tr("Apply template"), validation.message);
        return;
    }
    if (confirmDiscardChanges()) {
        apply(entry);
    }
}

void MaskLibraryDialog::editTemplate(const MaskLibrary::Template &entry, bool userEntry)
{
    if (userEntry && !canEditStore()) {
        return;
    }
    if (!confirmDiscardChanges()) {
        return;
    }
    m_builderPanel->setEditingName(userEntry ? entry.title : QString());
    m_builderPanel->loadPreset(entry);
    m_builderPanel->setDescription(entry.description);
    m_tabs->setCurrentWidget(m_builderPanel);
    m_builderPanel->updateAll();
}

void MaskLibraryDialog::saveBuilderTemplate()
{
    if (m_hexCharset || !canEditStore()) {
        return;
    }
    if (m_builderPanel->mask().isEmpty() || !m_builderPanel->validation().ok()) {
        return;
    }

    QString name = m_builderPanel->editingName();
    if (name.isEmpty()) {
        bool ok = false;
        name = QInputDialog::getText(this, tr("Save template"), tr("Name:"), QLineEdit::Normal,
                                     QString(), &ok)
                   .trimmed();
        if (!ok || name.isEmpty()) {
            return;
        }
    }

    const MaskLibrary::Template entry{m_builderPanel->preset(), MaskLibrary::TemplateCategory::User,
                                      name, m_builderPanel->description(), QString()};
    QString error;
    const bool saved = m_builderPanel->editingName().isEmpty()
                           ? m_store->add(entry, &error)
                           : m_store->update(m_builderPanel->editingName(), entry, &error);
    if (!saved) {
        showPlainMessage(this, QMessageBox::Warning, tr("Save template"), error);
        return;
    }
    m_builderPanel->markSaved();
    refreshStore();
    m_templatePanel->selectUserTemplate(name);
    m_tabs->setCurrentWidget(m_templatePanel);
}

void MaskLibraryDialog::renameSelectedTemplate()
{
    const std::optional<MaskLibrary::Template> selected = m_templatePanel->selectedTemplate();
    if (!selected || !m_templatePanel->selectedIsUser() || !canEditStore()) {
        return;
    }
    const QString currentName = selected->title;

    bool ok = false;
    const QString newName = QInputDialog::getText(this, tr("Rename template"), tr("Name:"),
                                                  QLineEdit::Normal, currentName, &ok)
                                .trimmed();
    // Re-entering the entry's own name is a no-op, not a collision.
    if (!ok || newName.isEmpty() || newName == currentName) {
        return;
    }

    QString error;
    if (!m_store->rename(currentName, newName, &error)) {
        showPlainMessage(this, QMessageBox::Warning, tr("Rename template"), error);
        return;
    }
    if (m_builderPanel->editingName().compare(currentName, Qt::CaseInsensitive) == 0) {
        m_builderPanel->setEditingName(newName);
    }
    refreshStore();
    m_templatePanel->selectUserTemplate(newName);
}

void MaskLibraryDialog::deleteSelectedTemplate()
{
    const std::optional<MaskLibrary::Template> selected = m_templatePanel->selectedTemplate();
    if (!selected || !m_templatePanel->selectedIsUser() || !canEditStore()) {
        return;
    }
    const QString name = selected->title;
    QMessageBox confirm(QMessageBox::Question, tr("Delete template"),
                        tr("Delete the template “%1”?").arg(name),
                        QMessageBox::Yes | QMessageBox::No, this);
    confirm.setTextFormat(Qt::PlainText);
    confirm.setDefaultButton(QMessageBox::No);
    if (confirm.exec() != QMessageBox::Yes) {
        return;
    }
    QString error;
    if (!m_store->remove(name, &error)) {
        showPlainMessage(this, QMessageBox::Warning, tr("Delete template"), error);
        return;
    }
    if (m_builderPanel->editingName().compare(name, Qt::CaseInsensitive) == 0) {
        m_builderPanel->stopEditing();
    }
    refreshStore();
}

void MaskLibraryDialog::importLibrary()
{
    if (m_store == nullptr) {
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this, tr("Import mask library"),
                                                      suggestedFolder(), jsonFileFilter());
    if (path.isEmpty()) {
        return;
    }
    QString error;
    const std::optional<QStringList> report = m_store->importFile(path, &error);
    if (!report) {
        showPlainMessage(this, QMessageBox::Warning, tr("Import mask library"), error);
        return;
    }
    refreshStore();
    showPlainMessage(this, QMessageBox::Information, tr("Import mask library"),
                     report->join(QLatin1Char('\n')));
}

void MaskLibraryDialog::exportLibrary()
{
    if (m_store == nullptr) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Export mask library"),
        suggestedExportPath(AppConstants::Files::MaskLibraryExport), jsonFileFilter());
    if (path.isEmpty()) {
        return;
    }
    QString error;
    if (!m_store->exportFile(path, &error)) {
        showPlainMessage(this, QMessageBox::Warning, tr("Export mask library"), error);
        return;
    }
    showPlainMessage(this, QMessageBox::Information, tr("Export mask library"),
                     tr("Exported to “%1”.").arg(QDir::toNativeSeparators(path)));
}
