#include "nexus/ui/help/HelpWorkspace.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTreeWidget>
#include <QTextBrowser>
#include <QFrame>
#include <QStyle>
#include <QIcon>

namespace nexus::ui::help {

HelpWorkspace::HelpWorkspace(QWidget* parent) : QWidget(parent) {
    buildUi();
}

void HelpWorkspace::buildUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("NexusAI Desktop Help & Documentation Center"),
        tr("Comprehensive guides, keyboard shortcut reference, system architecture notes, and troubleshooting diagnostics."),
        this);
    mainLayout->addWidget(headerWidget);

    // Search Bar
    searchEdit_ = new QLineEdit(this);
    searchEdit_->setPlaceholderText(tr("Search help topics, shortcuts, or system guides..."));
    searchEdit_->setClearButtonEnabled(true);
    connect(searchEdit_, &QLineEdit::textChanged, this, &HelpWorkspace::filterHelpTopics);
    mainLayout->addWidget(searchEdit_);

    // Content Split: Topics Tree vs HTML Rendered Documentation
    auto* contentSplit = new QHBoxLayout();
    contentSplit->setSpacing(12);

    topicsTree_ = new QTreeWidget(this);
    topicsTree_->setHeaderHidden(true);

    auto* itemGettingStarted = new QTreeWidgetItem(topicsTree_, {tr("Getting Started")});
    itemGettingStarted->setIcon(0, QIcon::fromTheme("help-browser", style()->standardIcon(QStyle::SP_MessageBoxQuestion)));
    new QTreeWidgetItem(itemGettingStarted, {tr("Welcome to NexusAI")});
    new QTreeWidgetItem(itemGettingStarted, {tr("Configuring AI Providers")});
    new QTreeWidgetItem(itemGettingStarted, {tr("Workspace Overview")});
    itemGettingStarted->setExpanded(true);

    auto* itemShortcuts = new QTreeWidgetItem(topicsTree_, {tr("Keyboard Shortcuts")});
    itemShortcuts->setIcon(0, QIcon::fromTheme("input-keyboard", style()->standardIcon(QStyle::SP_CommandLink)));
    new QTreeWidgetItem(itemShortcuts, {tr("Command Palette (Ctrl+Shift+P)")});
    new QTreeWidgetItem(itemShortcuts, {tr("Toggle Sidebar & Theme")});

    auto* itemSecurity = new QTreeWidgetItem(topicsTree_, {tr("Security & Sandbox")});
    itemSecurity->setIcon(0, QIcon::fromTheme("security-high", style()->standardIcon(QStyle::SP_VistaShield)));
    new QTreeWidgetItem(itemSecurity, {tr("Command Execution Risk Levels")});
    new QTreeWidgetItem(itemSecurity, {tr("Managing Forbidden Rules")});

    contentSplit->addWidget(topicsTree_, 1);

    docViewer_ = new QTextBrowser(this);
    docViewer_->setHtml(
        "<h2>Welcome to NexusAI Production Desktop</h2>"
        "<p>NexusAI is a high-performance cross-platform AI desktop application built natively in C++20 and Qt6.</p>"
        "<h3>Key Features & Capabilities:</h3>"
        "<ul>"
        "<li><b>Multi-Provider AI Engine:</b> Seamlessly query Gemini, DeepSeek, OpenAI, Groq, and local Ollama models.</li>"
        "<li><b>Interactive AI Models Inventory:</b> Manage online/offline status, API keys, and context window limits.</li>"
        "<li><b>Security & Sandbox Engine:</b> Real-time evaluation of bash commands and file path risks before execution.</li>"
        "<li><b>Workflow Automation:</b> Event-driven triggers and automated background execution pipelines.</li>"
        "<li><b>Plugin System:</b> Dynamic module loader for system tools and extensions.</li>"
        "</ul>"
        "<h3>Keyboard Shortcuts:</h3>"
        "<ul>"
        "<li><kbd>Ctrl+Shift+P</kbd> — Open Command Palette</li>"
        "<li><kbd>Ctrl+Shift+T</kbd> — Toggle Light/Dark Theme</li>"
        "<li><kbd>Ctrl+Shift+B</kbd> — Toggle Navigation Sidebar</li>"
        "</ul>");
    contentSplit->addWidget(docViewer_, 2);

    mainLayout->addLayout(contentSplit, 1);
}

void HelpWorkspace::filterHelpTopics(const QString& query) {
    const QString q = query.trimmed().toLower();
    for (int i = 0; i < topicsTree_->topLevelItemCount(); ++i) {
        auto* topItem = topicsTree_->topLevelItem(i);
        bool anyChildMatch = false;
        for (int j = 0; j < topItem->childCount(); ++j) {
            auto* child = topItem->child(j);
            bool match = q.isEmpty() || child->text(0).toLower().contains(q);
            child->setHidden(!match);
            if (match) anyChildMatch = true;
        }
        topItem->setHidden(!anyChildMatch && !q.isEmpty());
    }
}

} // namespace nexus::ui::help
