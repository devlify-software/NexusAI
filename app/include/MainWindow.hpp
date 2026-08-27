#pragma once

#include <QMainWindow>

#include <memory>
#include <vector>

#include "nexus/core/commands/CommandRegistry.hpp"

namespace nexus::core::config {
class ConfigurationManager;
}
namespace nexus::core::theme {
class ThemeManager;
enum class ThemeMode;
}
namespace nexus::core::notifications {
class NotificationCenter;
}
namespace nexus::core::i18n {
class LocalizationManager;
}
namespace nexus::core::ai {
class AIEngine;
}
namespace nexus::core::chat {
class ConversationStore;
}
namespace nexus::core::profile {
class ProfileManager;
}

namespace nexus::core::plugins {
class PluginManager;
}
namespace nexus::core::security {
class SecurityPolicyManager;
}
namespace nexus::core::automation {
class WorkflowEngine;
}
#include "nexus/core/security/PermissionManager.hpp"
#include "nexus/core/config/RenderingOptimizer.hpp"

QT_BEGIN_NAMESPACE
class QStackedWidget;
QT_END_NAMESPACE

namespace nexus::core::diagnostics {
class UpdateManager;
}

namespace nexus::ui::shell {
class HeaderBar;
class Sidebar;
class AppStatusBar;
class CommandPalette;
class WindowStateStore;
class TrayManager;
}

namespace nexus::ui::docking {
class PanelManager;
}

namespace nexus::ui::notifications {
class ToastOverlay;
class NotificationHistoryPanel;
}

namespace nexus::ui::profile {
class ProfilePanel;
}

namespace nexus::core::voice {
class VoiceEngine;
}
namespace nexus::core::ai {
class AgentMemoryStore;
}
namespace nexus::core::database {
class BackupManager;
}

namespace nexus::app {

/// The application shell: header, collapsible sidebar, a central stacked
/// area with fully implemented workspaces, status bar, and global command palette.
class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(std::shared_ptr<core::config::ConfigurationManager> config,
              std::shared_ptr<core::theme::ThemeManager> theme,
              std::shared_ptr<core::commands::CommandRegistry> commands,
              std::shared_ptr<core::notifications::NotificationCenter> notifications,
              std::shared_ptr<core::i18n::LocalizationManager> localization,
              std::shared_ptr<core::profile::ProfileManager> profile,
              std::shared_ptr<core::chat::ConversationStore> chatStore = nullptr,
              std::shared_ptr<core::ai::AIEngine> aiEngine = nullptr,
              std::shared_ptr<core::plugins::PluginManager> pluginManager = nullptr,
              std::shared_ptr<core::security::SecurityPolicyManager> securityManager = nullptr,
              std::shared_ptr<core::automation::WorkflowEngine> workflowEngine = nullptr,
              std::shared_ptr<core::voice::VoiceEngine> voiceEngine = nullptr,
              std::shared_ptr<core::ai::AgentMemoryStore> memoryStore = nullptr,
              std::shared_ptr<core::security::PermissionManager> permissionManager = nullptr,
              std::shared_ptr<core::config::RenderingOptimizer> renderingOptimizer = nullptr,
              std::shared_ptr<core::database::BackupManager> backupManager = nullptr,
              QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildUi();
    void registerShellCommands();
    void registerShellPanels();
    void saveCurrentAsWorkspaceProfile(const QString& name);
    void loadWorkspaceProfile(const QString& name);
    void navigateTo(const QString& itemId);
    void applyThemeStylesheet(core::theme::ThemeMode resolvedMode);

    std::shared_ptr<core::config::ConfigurationManager> config_;
    std::shared_ptr<core::theme::ThemeManager> theme_;
    std::shared_ptr<core::commands::CommandRegistry> commands_;
    std::shared_ptr<core::notifications::NotificationCenter> notifications_;
    std::shared_ptr<core::i18n::LocalizationManager> localization_;
    std::shared_ptr<core::profile::ProfileManager> profile_;
    std::shared_ptr<core::chat::ConversationStore> chatStore_;
    std::shared_ptr<core::ai::AIEngine> aiEngine_;
    std::shared_ptr<core::plugins::PluginManager> pluginManager_;
    std::shared_ptr<core::security::SecurityPolicyManager> securityManager_;
    std::shared_ptr<core::automation::WorkflowEngine> workflowEngine_;
    std::shared_ptr<core::diagnostics::UpdateManager> updateManager_;
    std::shared_ptr<core::voice::VoiceEngine> voiceEngine_;
    std::shared_ptr<core::ai::AgentMemoryStore> memoryStore_;
    std::shared_ptr<core::security::PermissionManager> permissionManager_;
    std::shared_ptr<core::config::RenderingOptimizer> renderingOptimizer_;
    std::shared_ptr<core::database::BackupManager> backupManager_;
    std::unique_ptr<ui::shell::WindowStateStore> windowStateStore_;
    std::unique_ptr<ui::docking::PanelManager> panelManager_;
    std::unique_ptr<ui::shell::TrayManager> trayManager_;
    ui::notifications::ToastOverlay* toastOverlay_ = nullptr;

    ui::shell::HeaderBar* headerBar_ = nullptr;
    ui::shell::Sidebar* sidebar_ = nullptr;
    ui::shell::AppStatusBar* statusBar_ = nullptr;
    ui::shell::CommandPalette* commandPalette_ = nullptr;
    QStackedWidget* centralStack_ = nullptr;
    QTabWidget* centralTabWidget_ = nullptr;
    QWidget* floatingVoiceWidget_ = nullptr;

    std::vector<QString> pageOrder_;
};

} // namespace nexus::app
