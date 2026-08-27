#pragma once

#include <QApplication>

#include <memory>

#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/chat/ConversationStore.hpp"
#include "nexus/core/commands/CommandRegistry.hpp"
#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/database/DatabaseManager.hpp"
#include "nexus/core/database/BackupManager.hpp"
#include "nexus/core/di/ServiceContainer.hpp"
#include "nexus/core/events/EventBus.hpp"
#include "nexus/core/i18n/LocalizationManager.hpp"
#include "nexus/core/logging/Logger.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"
#include "nexus/core/automation/WorkflowEngine.hpp"
#include "nexus/core/filesystem/WorkspaceScanner.hpp"
#include "nexus/core/network/HttpClientManager.hpp"
#include "nexus/core/plugins/PluginManager.hpp"
#include "nexus/core/profile/ProfileManager.hpp"
#include "nexus/core/reminders/ReminderService.hpp"
#include "nexus/core/reminders/ReminderStore.hpp"
#include "nexus/core/reminders/MemoryFactStore.hpp"
#include "nexus/core/scheduler/TaskScheduler.hpp"
#include "nexus/core/security/SecurityPolicyManager.hpp"
#include "nexus/core/security/PermissionManager.hpp"
#include "nexus/core/config/RenderingOptimizer.hpp"
#include "nexus/core/theme/ThemeManager.hpp"

namespace nexus::app {

class MainWindow;

/// Owns the full Phase 1 bootstrap sequence: Qt application, logger,
/// configuration manager, and service container, in that order (logging
/// must exist before anything else can report failures meaningfully).
///
/// Construction performs all initialization; run() starts the Qt event
/// loop and returns the process exit code.
class Application final {
public:
    Application(int& argc, char** argv);
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    int run();

private:
    void bootstrap();

    QApplication qtApp_;
    std::shared_ptr<core::logging::Logger> logger_;
    std::shared_ptr<core::config::ConfigurationManager> config_;
    std::shared_ptr<core::theme::ThemeManager> theme_;
    std::shared_ptr<core::commands::CommandRegistry> commands_;
    std::shared_ptr<core::notifications::NotificationCenter> notifications_;
    std::shared_ptr<core::i18n::LocalizationManager> localization_;
    std::shared_ptr<core::profile::ProfileManager> profile_;
    std::shared_ptr<core::database::DatabaseManager> db_;
    std::shared_ptr<core::database::BackupManager> backupManager_;
    std::shared_ptr<core::events::EventBus> eventBus_;
    std::shared_ptr<core::ai::AIEngine> aiEngine_;
    std::shared_ptr<core::chat::ConversationStore> chatStore_;
    std::shared_ptr<core::scheduler::TaskScheduler> scheduler_;
    std::shared_ptr<core::reminders::ReminderStore> reminderStore_;
    std::shared_ptr<core::reminders::MemoryFactStore> memoryFactStore_;
    std::shared_ptr<core::reminders::ReminderService> reminderService_;
    std::shared_ptr<core::plugins::PluginManager> pluginManager_;
    std::shared_ptr<core::security::SecurityPolicyManager> security_;
    std::shared_ptr<core::security::PermissionManager> permissionManager_;
    std::shared_ptr<core::config::RenderingOptimizer> renderingOptimizer_;
    std::shared_ptr<core::automation::WorkflowEngine> workflowEngine_;
    std::shared_ptr<core::filesystem::WorkspaceScanner> scanner_;
    std::shared_ptr<core::network::HttpClientManager> httpClient_;
    std::unique_ptr<core::di::ServiceContainer> container_;
    std::unique_ptr<MainWindow> mainWindow_;
};

} // namespace nexus::app
