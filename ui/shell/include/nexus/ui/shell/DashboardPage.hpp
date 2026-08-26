#pragma once

#include <QElapsedTimer>
#include <QWidget>

#include <memory>

#include "nexus/core/commands/CommandRegistry.hpp"

namespace nexus::core::config {
class ConfigurationManager;
}
namespace nexus::core::theme {
class ThemeManager;
}

namespace nexus::ui::shell {

class InfoCard;
class RecentCommandsPanel;

/// The Dashboard nav destination. Assembles:
///  - a welcome header,
///  - real system-overview cards (theme, registered command count, schema
///    version, session uptime — all data this build can report truthfully;
///    no CPU/RAM/GPU placeholders),
///  - a quick-launch grid (one tile per sidebar destination),
///  - a Recent Activity section reusing RecentCommandsPanel rather than
///    duplicating its logic,
///  - honest empty states for Recent Conversations/Files/Projects, since
///    no conversation, file, or project model exists yet.
class DashboardPage final : public QWidget {
    Q_OBJECT

public:
    DashboardPage(std::shared_ptr<core::config::ConfigurationManager> config,
                 std::shared_ptr<core::theme::ThemeManager> theme,
                 std::shared_ptr<core::commands::CommandRegistry> commands,
                 QWidget* parent = nullptr);

signals:
    void navigateRequested(QString itemId);

public slots:
    void refresh();

private:
    QWidget* buildOverviewSection();
    QWidget* buildQuickLaunchSection();

    std::shared_ptr<core::config::ConfigurationManager> config_;
    std::shared_ptr<core::theme::ThemeManager> theme_;
    std::shared_ptr<core::commands::CommandRegistry> commands_;

    InfoCard* themeCard_ = nullptr;
    InfoCard* commandCountCard_ = nullptr;
    InfoCard* schemaVersionCard_ = nullptr;
    InfoCard* uptimeCard_ = nullptr;
    RecentCommandsPanel* recentActivity_ = nullptr;

    QElapsedTimer sessionTimer_;
};

} // namespace nexus::ui::shell
