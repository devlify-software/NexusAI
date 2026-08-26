#include "nexus/ui/shell/AppStatusBar.hpp"

#include <QApplication>
#include <QLabel>

namespace nexus::ui::shell {

AppStatusBar::AppStatusBar(QWidget* parent) : QStatusBar(parent) {
    workspaceLabel_ = new QLabel("Workspace: Dashboard", this);
    themeLabel_ = new QLabel(this);
    commandCountLabel_ = new QLabel(this);
    versionLabel_ = new QLabel(
        QString("NexusAI %1").arg(QCoreApplication::applicationVersion()), this);

    addWidget(workspaceLabel_);
    addWidget(themeLabel_);
    addWidget(commandCountLabel_);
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

} // namespace nexus::ui::shell
