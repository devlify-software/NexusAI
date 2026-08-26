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

/// A modern, Vercel/Linear-inspired NexusAI Dashboard workspace page.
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
    QWidget* buildHeaderSection();
    QWidget* buildHeadlineCardsSection();
    QWidget* buildQuickLaunchSection();
    QWidget* buildSystemStatusStrip();

    std::shared_ptr<core::config::ConfigurationManager> config_;
    std::shared_ptr<core::theme::ThemeManager> theme_;
    std::shared_ptr<core::commands::CommandRegistry> commands_;

    InfoCard* aiModelCard_ = nullptr;
    InfoCard* commandCountCard_ = nullptr;
    InfoCard* themeCard_ = nullptr;
    InfoCard* environmentCard_ = nullptr;

    InfoCard* uptimeCard_ = nullptr;
    InfoCard* schemaVersionCard_ = nullptr;
    InfoCard* dbStatusCard_ = nullptr;

    RecentCommandsPanel* recentActivity_ = nullptr;

    QElapsedTimer sessionTimer_;
};

} // namespace nexus::ui::shell
