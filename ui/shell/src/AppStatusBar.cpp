#include "nexus/ui/shell/AppStatusBar.hpp"

#include <QApplication>
#include <QLabel>

namespace nexus::ui::shell {

AppStatusBar::AppStatusBar(QWidget* parent) : QStatusBar(parent) {
    workspaceLabel_ = new QLabel("Workspace: Dashboard", this);
    themeLabel_ = new QLabel(this);
    commandCountLabel_ = new QLabel(this);

    activePermissionBadge_ = new QLabel(this);
    activePermissionBadge_->setStyleSheet("padding: 2px 8px; background: rgba(245, 158, 11, 0.2); color: #fbbf24; border: 1px solid #f59e0b; border-radius: 4px; font-weight: 600; font-size: 11px;");
    activePermissionBadge_->hide();

    performanceModeBadge_ = new QLabel("⚡ Perf Mode", this);
    performanceModeBadge_->setStyleSheet("padding: 2px 8px; background: rgba(16, 185, 129, 0.2); color: #34d399; border: 1px solid #10b981; border-radius: 4px; font-weight: 600; font-size: 11px;");
    performanceModeBadge_->hide();

    versionLabel_ = new QLabel(
        QString("NexusAI %1").arg(QCoreApplication::applicationVersion()), this);

    addWidget(workspaceLabel_);
    addWidget(themeLabel_);
    addWidget(commandCountLabel_);
    addWidget(activePermissionBadge_);
    addPermanentWidget(performanceModeBadge_);
    addPermanentWidget(versionLabel_);
}

void AppStatusBar::setActiveWorkspace(const QString& workspaceLabel) {
    workspaceLabel_->setText("Workspace: " + workspaceLabel);
}

void AppStatusBar::setThemeName(const QString& themeName) {
    themeLabel_->setText("Theme: " + themeName);
}

void AppStatusBar::setCommandCount(int count) {
    commandCountLabel_->setText(QString("Commands: %1").arg(count));
}

void AppStatusBar::setActivePermissionStatus(const QString& agentId, const QString& actionDetails, bool active) {
    if (active) {
        const QString name = agentId.isEmpty() ? "Agent" : agentId;
        activePermissionBadge_->setText(QString("⚡ %1: %2").arg(name, actionDetails));
        activePermissionBadge_->show();
    } else {
        activePermissionBadge_->hide();
    }
}

void AppStatusBar::setPerformanceModeActive(bool active) {
    if (active) {
        performanceModeBadge_->show();
    } else {
        performanceModeBadge_->hide();
    }
}

} // namespace nexus::ui::shell
