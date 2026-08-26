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
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    const auto appName = config_->get<std::string>("app.name", "NexusAI");
    auto* welcome = new QLabel(
        QString("Welcome to %1").arg(QString::fromStdString(appName)), content);
    welcome->setStyleSheet("font-size: 22px; font-weight: 600;");
    layout->addWidget(welcome);

    layout->addWidget(buildOverviewSection());
    layout->addWidget(buildQuickLaunchSection());

    auto* activityGroup = new QGroupBox(tr("Recent Activity"), content);
    auto* activityLayout = new QVBoxLayout(activityGroup);
    recentActivity_ = new RecentCommandsPanel(commands_, activityGroup);
    recentActivity_->setMinimumHeight(160);
    activityLayout->addWidget(recentActivity_);
    layout->addWidget(activityGroup);

    auto* emptyStatesRow = new QHBoxLayout();
    emptyStatesRow->addWidget(new ui::widgets::EmptyStateWidget(
        tr("Recent Conversations"),
        tr("The AI Chat workspace exists, but its conversation list isn't shared with the "
           "Dashboard yet — open AI Chat to see it."),
        content));
    emptyStatesRow->addWidget(new ui::widgets::EmptyStateWidget(
        tr("Recent Files"), tr("No files yet — arrives with the Documents workspace."), content));
    emptyStatesRow->addWidget(new ui::widgets::EmptyStateWidget(
        tr("Recent Projects"), tr("No projects yet — arrives with the Workspace module."),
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

QWidget* DashboardPage::buildOverviewSection() {
    auto* group = new QGroupBox(tr("System Overview"), this);
    auto* grid = new QGridLayout(group);
    grid->setSpacing(12);

    themeCard_ = new InfoCard(tr("Theme"), group);
    commandCountCard_ = new InfoCard(tr("Commands Registered"), group);
    schemaVersionCard_ = new InfoCard(tr("Config Schema Version"), group);
    uptimeCard_ = new InfoCard(tr("Session Uptime"), group);
    uptimeCard_->setSubtitle(tr("since this window opened"));

    grid->addWidget(themeCard_, 0, 0);
    grid->addWidget(commandCountCard_, 0, 1);
    grid->addWidget(schemaVersionCard_, 0, 2);
    grid->addWidget(uptimeCard_, 0, 3);

    return group;
}

QWidget* DashboardPage::buildQuickLaunchSection() {
    auto* group = new QGroupBox(tr("Quick Launch"), this);
    auto* grid = new QGridLayout(group);
    grid->setSpacing(8);

    const auto items = defaultSidebarItems();
    constexpr int columns = 4;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto id = items[i].id;
        auto* button = new QPushButton(QString::fromStdString(items[i].label), group);
        button->setObjectName("quickLaunchTile");
        connect(button, &QPushButton::clicked, this,
               [this, id]() { emit navigateRequested(QString::fromStdString(id)); });
        grid->addWidget(button, static_cast<int>(i / columns), static_cast<int>(i % columns));
    }

    return group;
}

void DashboardPage::refresh() {
    themeCard_->setValue(theme_->resolvedMode() == ThemeMode::Dark ? tr("Dark") : tr("Light"));
    commandCountCard_->setValue(QString::number(commands_->all().size()));
    schemaVersionCard_->setValue(QString::number(config_->schemaVersion()));
    uptimeCard_->setValue(formatDuration(sessionTimer_.elapsed()));
    recentActivity_->refresh();
}

} // namespace nexus::ui::shell
