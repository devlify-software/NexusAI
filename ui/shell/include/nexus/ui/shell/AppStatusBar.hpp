#pragma once

#include <QStatusBar>

QT_BEGIN_NAMESPACE
class QLabel;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// Application status bar. Deliberately shows only data this build can
/// report truthfully today (active workspace, theme, command count, app
/// version). CPU/RAM/GPU/AI-engine/connection indicators require a system
/// telemetry module and an actual AI engine — neither exists yet — so they
/// are left out rather than populated with placeholder numbers.
class AppStatusBar final : public QStatusBar {
    Q_OBJECT

public:
    explicit AppStatusBar(QWidget* parent = nullptr);

    void setActiveWorkspace(const QString& workspaceLabel);
    void setThemeName(const QString& themeName);
    void setCommandCount(int count);
    void setActivePermissionStatus(const QString& agentId, const QString& actionDetails, bool active);
    void setPerformanceModeActive(bool active);

private:
    QLabel* workspaceLabel_ = nullptr;
    QLabel* themeLabel_ = nullptr;
    QLabel* commandCountLabel_ = nullptr;
    QLabel* activePermissionBadge_ = nullptr;
    QLabel* performanceModeBadge_ = nullptr;
    QLabel* versionLabel_ = nullptr;
};

} // namespace nexus::ui::shell
