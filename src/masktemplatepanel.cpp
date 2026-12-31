/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "masktemplatepanel.h"

#include "textutils.h"
#include "usermasklibrary.h"

#include <QAbstractItemView>
#include <QFont>
#include <QFontDatabase>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include <algorithm>
#include <cstdint>
#include <utility>

namespace
{
enum class TemplateRole : std::uint16_t {
    Index = Qt::UserRole,
    Source,
};
constexpr int BundledSource = 0;
constexpr int UserSource = 1;
constexpr int MaxMaskColumnWidth = 220;

int roleKey(TemplateRole role)
{
    return static_cast<int>(role);
}
} // namespace

MaskTemplatePanel::MaskTemplatePanel(
    bool hexCharset, MaskLibraryStore *store,
    std::function<QString(const MaskLibrary::Preset &)> commandPreviewProvider, QWidget *parent)
    : QWidget(parent), m_hexCharset(hexCharset), m_store(store),
      m_previewProvider(std::move(commandPreviewProvider)), m_tree(new QTreeWidget(this)),
      m_storeNote(new QLabel(this))
{
    setObjectName(QStringLiteral("tab_templates"));
    auto *layout = new QVBoxLayout(this);

    m_storeNote->setObjectName(QStringLiteral("label_store_note"));
    m_storeNote->setTextFormat(Qt::PlainText);
    m_storeNote->setWordWrap(true);
    m_storeNote->setVisible(false);
    layout->addWidget(m_storeNote);

    m_tree->setObjectName(QStringLiteral("treeWidget_templates"));
    m_tree->setColumnCount(2);
    m_tree->setHeaderLabels({tr("Template"), tr("Mask")});
    m_tree->setRootIsDecorated(true);
    m_tree->setAlternatingRowColors(true);
    m_tree->setUniformRowHeights(true);
    m_tree->setWordWrap(false);
    m_tree->setTextElideMode(Qt::ElideRight);
    m_tree->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tree->header()->setSectionsClickable(false);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::Fixed);

    auto *details = new QGroupBox(tr("Selected template"), this);
    details->setObjectName(QStringLiteral("groupBox_template_details"));
    details->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto *detailsLayout = new QVBoxLayout(details);

    // Fixed-height viewport: switching templates must not resize the details
    // box and make the tree above jump. Longer text scrolls inside instead.
    auto *detailsScroll = new QScrollArea(details);
    detailsScroll->setObjectName(QStringLiteral("scrollArea_template_details"));
    detailsScroll->setWidgetResizable(true);
    detailsScroll->setFrameShape(QFrame::NoFrame);
    detailsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    detailsScroll->viewport()->setAutoFillBackground(false);
    auto *detailsContent = new QWidget(detailsScroll);
    auto *detailsContentLayout = new QVBoxLayout(detailsContent);
    detailsContentLayout->setContentsMargins(0, 0, 0, 0);

    m_description = new QLabel(detailsContent);
    m_description->setObjectName(QStringLiteral("label_template_description"));
    m_description->setTextFormat(Qt::PlainText);
    m_description->setWordWrap(true);
    detailsContentLayout->addWidget(m_description);

    m_preset = new QLabel(detailsContent);
    m_preset->setObjectName(QStringLiteral("label_template_preset"));
    m_preset->setWordWrap(true);
    m_preset->setTextFormat(Qt::PlainText);
    m_preset->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_preset->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_preset->setVisible(false);
    detailsContentLayout->addWidget(m_preset);

    m_commandCaption = new QLabel(tr("Generated command:"), detailsContent);
    m_commandCaption->setObjectName(QStringLiteral("label_template_command_caption"));
    m_commandCaption->setVisible(false);
    detailsContentLayout->addWidget(m_commandCaption);
    m_command = new QLineEdit(detailsContent);
    m_command->setObjectName(QStringLiteral("lineEdit_template_command"));
    m_command->setReadOnly(true);
    m_command->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_command->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_command->setVisible(false);
    detailsContentLayout->addWidget(m_command);
    detailsContentLayout->addStretch();

    detailsScroll->setWidget(detailsContent);
    // Room for two description lines, two preset lines and the command row.
    detailsScroll->setFixedHeight(
        (4 * fontMetrics().lineSpacing()) + m_commandCaption->sizeHint().height()
        + m_command->sizeHint().height() + (3 * detailsContentLayout->spacing()) + 4);
    detailsLayout->addWidget(detailsScroll);

    auto *templateWarning = new QLabel(
        tr("Applying templates is disabled while “Charset is hex” is checked: shared templates "
           "do not carry that setting, and literal text could mean other bytes. Close this "
           "dialog and uncheck “Charset is hex” to apply a template."),
        details);
    templateWarning->setObjectName(QStringLiteral("label_template_hex_warning"));
    templateWarning->setWordWrap(true);
    templateWarning->setVisible(m_hexCharset);
    detailsLayout->addWidget(templateWarning);

    // Full-width details under the tree; a fixed side box wasted space.
    layout->addWidget(m_tree, 1);
    layout->addWidget(details);

    auto *templateNote = new QLabel(
        tr("Masks describe exact-length keyspaces; templates are starting points to edit "
           "after applying."),
        this);
    templateNote->setObjectName(QStringLiteral("label_template_note"));
    templateNote->setWordWrap(true);
    layout->addWidget(templateNote);

    auto *actions = new QHBoxLayout();
    m_apply = new QPushButton(tr("&Apply template"), this);
    m_apply->setObjectName(QStringLiteral("pushButton_apply_template"));
    m_apply->setEnabled(false);
    actions->addWidget(m_apply);

    m_rename = new QPushButton(tr("&Rename…"), this);
    m_rename->setObjectName(QStringLiteral("pushButton_rename_template"));
    actions->addWidget(m_rename);

    m_delete = new QPushButton(tr("&Delete"), this);
    m_delete->setObjectName(QStringLiteral("pushButton_delete_template"));
    actions->addWidget(m_delete);

    m_edit = new QPushButton(tr("&Edit"), this);
    m_edit->setObjectName(QStringLiteral("pushButton_edit_template"));
    actions->addWidget(m_edit);
    actions->addStretch();
    layout->addLayout(actions);

    auto *library = new QHBoxLayout();
    library->addStretch();
    m_import = new QPushButton(tr("&Import library…"), this);
    m_import->setObjectName(QStringLiteral("pushButton_import_mask_library"));
    library->addWidget(m_import);

    m_export = new QPushButton(tr("E&xport library…"), this);
    m_export->setObjectName(QStringLiteral("pushButton_export_mask_library"));
    library->addWidget(m_export);
    layout->addLayout(library);

    connect(m_tree, &QTreeWidget::itemSelectionChanged, this,
            &MaskTemplatePanel::updateTemplateApply);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *item, int) {
        m_tree->setCurrentItem(item);
        if (const std::optional<MaskLibrary::Template> entry = selectedTemplate()) {
            emit editRequested(*entry, selectedIsUser());
        }
    });
    connect(m_apply, &QPushButton::clicked, this, [this] {
        if (const std::optional<MaskLibrary::Template> entry = selectedTemplate()) {
            emit applyRequested(*entry);
        }
    });
    connect(m_rename, &QPushButton::clicked, this, &MaskTemplatePanel::renameRequested);
    connect(m_delete, &QPushButton::clicked, this, &MaskTemplatePanel::deleteRequested);
    connect(m_edit, &QPushButton::clicked, this, [this] {
        if (const std::optional<MaskLibrary::Template> entry = selectedTemplate()) {
            emit editRequested(*entry, selectedIsUser());
        }
    });
    connect(m_import, &QPushButton::clicked, this, &MaskTemplatePanel::importRequested);
    connect(m_export, &QPushButton::clicked, this, &MaskTemplatePanel::exportRequested);

    updateUserButtons();
    refresh();
}

void MaskTemplatePanel::refresh()
{
    const QString note = m_store != nullptr ? m_store->note() : QString();
    m_storeNote->setText(note);
    m_storeNote->setVisible(!note.isEmpty());
    rebuildTemplateTree();
    updateTemplateApply();
}

QList<MaskLibrary::Template> MaskTemplatePanel::userTemplates() const
{
    return m_store != nullptr ? m_store->entries() : QList<MaskLibrary::Template>();
}

bool MaskTemplatePanel::canEditStore() const
{
    return m_store != nullptr && !m_store->isReadOnly();
}

void MaskTemplatePanel::rebuildTemplateTree()
{
    m_tree->clear();

    const auto categoryItem = [this](const QString &text) {
        auto *item = new QTreeWidgetItem(m_tree, {text});
        item->setFirstColumnSpanned(true);
        item->setFlags(Qt::ItemIsEnabled);
        item->setData(0, roleKey(TemplateRole::Index), -1);
        QFont font = item->font(0);
        font.setBold(true);
        item->setFont(0, font);
        return item;
    };

    const auto templateItem = [](QTreeWidgetItem *parent, const MaskLibrary::Template &entry,
                                 int index, int source) {
        auto *item = new QTreeWidgetItem(parent, {entry.title, entry.mask});
        item->setData(0, roleKey(TemplateRole::Index), index);
        item->setData(0, roleKey(TemplateRole::Source), source);
        item->setToolTip(0, escapeRichText(entry.title));
        item->setData(0, Qt::AccessibleTextRole, entry.title);
        item->setToolTip(1, escapeRichText(entry.mask));
        item->setData(1, Qt::AccessibleTextRole, entry.mask);
        return item;
    };

    const auto categoryTitle = [](MaskLibrary::TemplateCategory category) {
        switch (category) {
        case MaskLibrary::TemplateCategory::Numbers:
            return tr("Numbers");
        case MaskLibrary::TemplateCategory::Lowercase:
            return tr("Lowercase letters");
        case MaskLibrary::TemplateCategory::MixedCase:
            return tr("Mixed case");
        case MaskLibrary::TemplateCategory::Alphanumeric:
            return tr("Letters and digits");
        case MaskLibrary::TemplateCategory::Hexadecimal:
            return tr("Hexadecimal");
        case MaskLibrary::TemplateCategory::PrefixSuffix:
            return tr("Prefixes and suffixes");
        case MaskLibrary::TemplateCategory::Special:
            return tr("Special characters");
        case MaskLibrary::TemplateCategory::Custom:
            return tr("Custom charsets");
        case MaskLibrary::TemplateCategory::User:
            return tr("My templates");
        }
        return QString();
    };

    const QList<MaskLibrary::Template> &templates = MaskLibrary::templates();
    std::optional<MaskLibrary::TemplateCategory> currentCategory;
    QTreeWidgetItem *category = nullptr;
    for (int i = 0; i < templates.size(); ++i) {
        const MaskLibrary::Template &entry = templates.at(i);
        if (!currentCategory || entry.category != *currentCategory) {
            currentCategory = entry.category;
            category = categoryItem(categoryTitle(entry.category));
        }
        templateItem(category, entry, i, BundledSource);
    }

    const QList<MaskLibrary::Template> entries = userTemplates();
    if (!entries.isEmpty()) {
        QTreeWidgetItem *userCategory =
            categoryItem(categoryTitle(MaskLibrary::TemplateCategory::User));
        userCategory->setData(0, roleKey(TemplateRole::Source), UserSource);
        for (int i = 0; i < entries.size(); ++i) {
            templateItem(userCategory, entries.at(i), i, UserSource);
        }
    }

    // Expand before measuring: resizeColumnToContents() only sees rows the
    // view can show, and collapsed categories hide every mask row. Cap the
    // width so long masks elide instead of crowding names.
    m_tree->expandAll();
    m_tree->resizeColumnToContents(1);
    m_tree->setColumnWidth(1, std::min(m_tree->columnWidth(1), MaxMaskColumnWidth));
}

void MaskTemplatePanel::updateTemplateApply()
{
    const std::optional<MaskLibrary::Template> entry = selectedTemplate();
    if (!entry) {
        m_description->setText(tr("Select a template to see its description and preset."));
        m_description->setVisible(true);
        m_preset->clear();
        m_preset->setToolTip(QString());
        m_preset->setVisible(false);
        m_command->clear();
        m_command->setToolTip(QString());
        m_command->setVisible(false);
        m_commandCaption->setVisible(false);
        m_apply->setEnabled(false);
        m_apply->setToolTip(QString());
        updateUserButtons();
        return;
    }
    QString description = entry->description;
    if (!entry->example.isEmpty()) {
        if (!description.isEmpty()) {
            description += QLatin1Char('\n');
        }
        description += tr("Example: %1").arg(entry->example);
    }
    m_description->setText(description);
    m_description->setVisible(!description.isEmpty());

    QStringList preset;
    for (int i = 0; std::cmp_less(i, entry->charsets.size()); ++i) {
        if (!entry->charsets.at(i).isEmpty()) {
            preset << QStringLiteral("?%1 = %2").arg(i + 1).arg(entry->charsets.at(i));
        }
    }
    if (entry->increment) {
        QString range;
        if (entry->incrementMin == 0 && entry->incrementMax == 0) {
            range = tr("on");
        } else if (entry->incrementMax == 0) {
            range = tr("from %1").arg(entry->incrementMin);
        } else if (entry->incrementMin == 0) {
            range = tr("up to %1").arg(entry->incrementMax);
        } else {
            range = tr("%1–%2").arg(entry->incrementMin).arg(entry->incrementMax);
        }
        preset << (entry->incrementInverse ? tr("Increment: %1 (right-to-left)").arg(range)
                                           : tr("Increment: %1").arg(range));
    }
    const QString presetText = preset.join(QLatin1Char('\n'));
    m_preset->setText(presetText);
    m_preset->setToolTip(escapeRichText(presetText));
    m_preset->setVisible(!preset.isEmpty());

    const QString command = m_previewProvider ? m_previewProvider(*entry) : QString();
    m_command->setText(command);
    m_command->setCursorPosition(0);
    m_command->setToolTip(escapeRichText(command));
    m_command->setVisible(!command.isEmpty());
    m_commandCaption->setVisible(!command.isEmpty());

    bool canApply = !m_hexCharset;
    QString applyProblem;
    if (canApply) {
        const MaskLibrary::ValidationOptions options = MaskLibrary::validationOptions(
            AttackMode::BruteForce, false, m_store != nullptr ? m_store->hashcatPath() : QString(),
            /*literalMaskOnly=*/true);
        const MaskLibrary::ValidationResult validation =
            MaskLibrary::validatePreset(*entry, options);
        canApply = validation.ok();
        applyProblem = validation.message;
    }
    m_apply->setEnabled(canApply);
    m_apply->setToolTip(canApply ? QString() : applyProblem);
    updateUserButtons();
}

void MaskTemplatePanel::updateUserButtons()
{
    if (m_rename == nullptr) {
        return;
    }
    const std::optional<MaskLibrary::Template> entry = selectedTemplate();
    const bool userEntry = entry.has_value() && selectedIsUser();
    const bool canMutate = canEditStore();
    m_rename->setEnabled(userEntry && canMutate);
    m_delete->setEnabled(userEntry && canMutate);
    m_edit->setEnabled(entry.has_value() && (!userEntry || canMutate));
    m_edit->setText(userEntry ? tr("&Edit in builder") : tr("&Open in builder"));
    m_edit->setToolTip(userEntry ? tr("Edit this template in the Builder tab.")
                                 : tr("Open this template in the Builder tab."));
    m_import->setEnabled(canMutate);
    m_export->setEnabled(canMutate);
}

bool MaskTemplatePanel::selectedIsUser() const
{
    const QTreeWidgetItem *item = m_tree ? m_tree->currentItem() : nullptr;
    return item != nullptr && item->data(0, roleKey(TemplateRole::Source)).toInt() == UserSource;
}

void MaskTemplatePanel::selectUserTemplate(const QString &name)
{
    for (QTreeWidgetItemIterator it(m_tree); *it != nullptr; ++it) {
        QTreeWidgetItem *item = *it;
        if (item->data(0, roleKey(TemplateRole::Source)).toInt() == UserSource
            && item->data(0, roleKey(TemplateRole::Index)).toInt() >= 0
            && item->text(0).compare(name, Qt::CaseInsensitive) == 0) {
            m_tree->setCurrentItem(item);
            if (QTreeWidgetItem *parent = item->parent()) {
                parent->setExpanded(true);
            }
            m_tree->scrollToItem(item);
            return;
        }
    }
}

std::optional<MaskLibrary::Template> MaskTemplatePanel::selectedTemplate() const
{
    const QTreeWidgetItem *item = m_tree ? m_tree->currentItem() : nullptr;
    if (item == nullptr) {
        return std::nullopt;
    }
    const QList<MaskLibrary::Template> entries =
        item->data(0, roleKey(TemplateRole::Source)).toInt() == UserSource
            ? userTemplates()
            : MaskLibrary::templates();
    const int index = item->data(0, roleKey(TemplateRole::Index)).toInt();
    if (index < 0 || index >= entries.size()) {
        return std::nullopt;
    }
    return entries.at(index);
}
