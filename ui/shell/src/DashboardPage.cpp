#include "nexus/ui/shell/DashboardPage.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/theme/ThemeManager.hpp"
#include "nexus/ui/shell/InfoCard.hpp"
#include "nexus/ui/shell/NavigationCatalog.hpp"
#include "nexus/ui/shell/RecentCommandsPanel.hpp"
#include "nexus/ui/widgets/EmptyStateWidget.hpp"

#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <set>

#include "nexus/ui/widgets/NexusCoreWidget.hpp"

namespace nexus::ui::shell {

using core::theme::ThemeMode;

namespace {
QString formatDuration(qint64 milliseconds) {
    const qint64 totalSeconds = milliseconds / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;
    if (hours > 0) {
        return QString("%1h %2m %3s").arg(hours).arg(minutes).arg(seconds);
    }
    if (minutes > 0) {
        return QString("%1m %2s").arg(minutes).arg(seconds);
    }
    return QString("%1s").arg(seconds);
}
} // namespace

DashboardPage::DashboardPage(std::shared_ptr<core::config::ConfigurationManager> config,
                             std::shared_ptr<core::theme::ThemeManager> theme,
                             std::shared_ptr<core::commands::CommandRegistry> commands,
                             QWidget* parent)
    : QWidget(parent),
      config_(std::move(config)),
      theme_(std::move(theme)),
      commands_(std::move(commands)) {
    sessionTimer_.start();

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto* content = new QWidget(scrollArea);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 28, 28, 28);
    layout->setSpacing(24);

    auto* nexusCore = new ui::widgets::NexusCoreWidget(content);
    connect(nexusCore, &ui::widgets::NexusCoreWidget::navigateRequested, this, &DashboardPage::navigateRequested);
    layout->addWidget(nexusCore);

    layout->addWidget(buildHeaderSection());
    layout->addWidget(buildHeadlineCardsSection());
    layout->addWidget(buildQuickLaunchSection());

    // Activity Group Container
    auto* activityGroup = new QGroupBox(tr("Recent Activity & Execution History"), content);
    auto* activityLayout = new QVBoxLayout(activityGroup);
    activityLayout->setContentsMargins(16, 20, 16, 16);
    recentActivity_ = new RecentCommandsPanel(commands_, activityGroup);
    recentActivity_->setMinimumHeight(140);
    activityLayout->addWidget(recentActivity_);
    layout->addWidget(activityGroup);

    // System Status Strip
    layout->addWidget(buildSystemStatusStrip());

    // Empty States Row
    auto* emptyStatesRow = new QHBoxLayout();
    emptyStatesRow->setSpacing(16);
    emptyStatesRow->addWidget(new ui::widgets::EmptyStateWidget(
        tr("Recent Conversations"),
        tr("AI Chat conversations will populate here automatically as you interact with Ollama models."),
        content));
    emptyStatesRow->addWidget(new ui::widgets::EmptyStateWidget(
        tr("Recent Files"), tr("No files opened yet — arrives with the Documents workspace."), content));
    emptyStatesRow->addWidget(new ui::widgets::EmptyStateWidget(
        tr("Recent Workspaces"), tr("No active projects yet — arrives with Workspace management."),
        content));
    layout->addLayout(emptyStatesRow);

    layout->addStretch(1);

    scrollArea->setWidget(content);
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->addWidget(scrollArea);

    auto* refreshTimer = new QTimer(this);
    refreshTimer->setInterval(1000);
    connect(refreshTimer, &QTimer::timeout, this, &DashboardPage::refresh);
    refreshTimer->start();

    refresh();
}

QWidget* DashboardPage::buildHeaderSection() {
    auto* container = new QWidget(this);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    const auto appName = config_->get<std::string>("app.name", "NexusAI");
    auto* titleLabel = new QLabel(QString("%1 Overview").arg(QString::fromStdString(appName)), container);
    titleLabel->setObjectName("pageTitle");

    auto* subtitleLabel = new QLabel("Intelligent C++ Desktop Operating System // Ollama AI Engine Active", container);
    subtitleLabel->setObjectName("pageSubtitle");

    layout->addWidget(titleLabel);
    layout->addWidget(subtitleLabel);
    return container;
}

QWidget* DashboardPage::buildHeadlineCardsSection() {
    auto* container = new QWidget(this);
    auto* grid = new QGridLayout(container);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(16);

    aiModelCard_ = new InfoCard(tr("Active AI Engine"), container);
    commandCountCard_ = new InfoCard(tr("Registered Commands"), container);
    themeCard_ = new InfoCard(tr("Workspace Theme"), container);
    environmentCard_ = new InfoCard(tr("Runtime Environment"), container);

    grid->addWidget(aiModelCard_, 0, 0);
    grid->addWidget(commandCountCard_, 0, 1);
    grid->addWidget(themeCard_, 0, 2);
    grid->addWidget(environmentCard_, 0, 3);

    return container;
}

QWidget* DashboardPage::buildQuickLaunchSection() {
    auto* group = new QGroupBox(tr("Quick Launch Workspace"), this);
    auto* mainLayout = new QVBoxLayout(group);
    mainLayout->setContentsMargins(16, 20, 16, 16);
    mainLayout->setSpacing(16);

    // Primary Core Services
    auto* primaryLabel = new QLabel(tr("PRIMARY AI WORKSPACES"), group);
    primaryLabel->setStyleSheet("font-size: 11px; font-weight: 700; color: #00F0FF; letter-spacing: 1px;");
    mainLayout->addWidget(primaryLabel);

    auto* primaryGrid = new QGridLayout();
    primaryGrid->setSpacing(12);

    const std::set<std::string> primaryIds = {
        "ai-chat", "agents", "knowledge-base", "automation", "models"
    };

    const auto items = defaultSidebarItems();
    int primaryCol = 0;
    int primaryRow = 0;
    int secondaryCol = 0;
    int secondaryRow = 0;

    auto* secondaryLabel = new QLabel(tr("DEVELOPER & SYSTEM TOOLS"), group);
    secondaryLabel->setStyleSheet("font-size: 11px; font-weight: 700; color: #7DD3FC; letter-spacing: 1px; margin-top: 8px;");

    auto* secondaryGrid = new QGridLayout();
    secondaryGrid->setSpacing(10);

    for (const auto& item : items) {
        const auto id = item.id;
        const QString label = QString::fromStdString(item.label);

        if (primaryIds.count(id)) {
            auto* btn = new QPushButton(label, group);
            btn->setObjectName("quickLaunchPrimaryTile");
            btn->setCursor(Qt::PointingHandCursor);
            connect(btn, &QPushButton::clicked, this,
                    [this, id]() { emit navigateRequested(QString::fromStdString(id)); });
            primaryGrid->addWidget(btn, primaryRow, primaryCol);
            primaryCol++;
            if (primaryCol >= 4) {
                primaryCol = 0;
                primaryRow++;
            }
        } else {
            auto* btn = new QPushButton(label, group);
            btn->setObjectName("quickLaunchSecondaryTile");
            btn->setCursor(Qt::PointingHandCursor);
            connect(btn, &QPushButton::clicked, this,
                    [this, id]() { emit navigateRequested(QString::fromStdString(id)); });
            secondaryGrid->addWidget(btn, secondaryRow, secondaryCol);
            secondaryCol++;
            if (secondaryCol >= 4) {
                secondaryCol = 0;
                secondaryRow++;
            }
        }
    }

    mainLayout->addLayout(primaryGrid);
    mainLayout->addWidget(secondaryLabel);
    mainLayout->addLayout(secondaryGrid);

    return group;
}

QWidget* DashboardPage::buildSystemStatusStrip() {
    auto* group = new QGroupBox(tr("System Status & Metrics"), this);
    auto* grid = new QGridLayout(group);
    grid->setContentsMargins(16, 20, 16, 16);
    grid->setSpacing(14);

    uptimeCard_ = new InfoCard(tr("Session Uptime"), group);
    uptimeCard_->setSubtitle(tr("Active desktop session duration"));

    schemaVersionCard_ = new InfoCard(tr("Config Schema"), group);
    schemaVersionCard_->setSubtitle(tr("System configuration version"));

    dbStatusCard_ = new InfoCard(tr("Database Service"), group);
    dbStatusCard_->setSubtitle(tr("SQLite persistent storage"));

    grid->addWidget(uptimeCard_, 0, 0);
    grid->addWidget(schemaVersionCard_, 0, 1);
    grid->addWidget(dbStatusCard_, 0, 2);

    return group;
}

void DashboardPage::refresh() {
    aiModelCard_->setValue("Ollama");
    aiModelCard_->setSubtitle(tr("● Local Failover Ready"));

    commandCountCard_->setValue(QString("%1 Ready").arg(commands_->all().size()));
    commandCountCard_->setSubtitle(tr("Shortcut: Ctrl+Shift+P"));

    themeCard_->setValue(theme_->resolvedMode() == ThemeMode::Dark ? tr("Dark HUD") : tr("Light"));
    themeCard_->setSubtitle(tr("Cyan accent theme"));

    environmentCard_->setValue("Linux C++20");
    environmentCard_->setSubtitle(tr("Qt 6 Native Build"));

    schemaVersionCard_->setValue(QString("v%1").arg(config_->schemaVersion()));
    dbStatusCard_->setValue("Active");
    uptimeCard_->setValue(formatDuration(sessionTimer_.elapsed()));

    recentActivity_->refresh();
}

} // namespace nexus::ui::shell
