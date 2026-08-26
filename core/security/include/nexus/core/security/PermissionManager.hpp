#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>

#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::core::security {

enum class PermissionCategory {
    System,
    FileSystem,
    Execution,
    Data,
    Automation
};

enum class PermissionScope {
    // System
    SystemStartup,
    BackgroundTray,
    Notifications,
    Microphone,
    Camera,
    SystemStartupModify,

    // FileSystem
    ReadFiles,
    CreateFiles,
    ModifyFiles,
    DeleteFiles,
    ExternalWorkspaceAccess,

    // Execution
    RunShellCommands,
    RunInstalledApps,
    InstallPlugins,

    // Data
    ReadKnowledgeBase,
    WriteKnowledgeBase,
    ClearMemory,
    NetworkAccess,

    // Automation
    CreateAutomations,
    ModifyAutomations,
    DeleteAutomations
};

enum class PermissionMode {
    Allow,  // Always Allow
    Ask,    // Ask Each Time (default for sensitive actions)
    Deny    // Always Deny
};

enum class PermissionResult {
    Allowed,
    Denied,
    PromptedAllowed,
    PromptedDenied
};

struct PermissionAuditEntry {
    std::size_t id = 0;
    QString timestamp;
    QString agentId; // Agent ID, "VoiceAssistant", "AutomationEngine", "System"
    PermissionScope scope;
    QString targetDetails;
    PermissionResult result;
    PermissionMode grantedMode;
    bool revocable = true;
};

using PermissionPromptCallback = std::function<void(
    const QString& agentId,
    PermissionScope scope,
    const QString& targetDetails,
    std::function<void(PermissionMode selectedMode)> responseHandler
)>;

class PermissionManager final : public QObject {
    Q_OBJECT

public:
    explicit PermissionManager(std::shared_ptr<config::ConfigurationManager> config, QObject* parent = nullptr);
    ~PermissionManager() override = default;

    static QString scopeToString(PermissionScope scope);
    static QString scopeToDisplayName(PermissionScope scope);
    static PermissionCategory scopeCategory(PermissionScope scope);
    static QString categoryToDisplayName(PermissionCategory category);

    [[nodiscard]] PermissionMode globalPermission(PermissionScope scope) const;
    void setGlobalPermission(PermissionScope scope, PermissionMode mode);

    [[nodiscard]] PermissionMode agentPermission(const QString& agentId, PermissionScope scope) const;
    void setAgentPermission(const QString& agentId, PermissionScope scope, PermissionMode mode);

    void setPromptCallback(PermissionPromptCallback callback);

    /// Evaluates permission for an agent/voice action. If 'Ask', triggers prompt callback or returns false.
    [[nodiscard]] bool checkPermission(
        const QString& agentId,
        PermissionScope scope,
        const QString& targetDetails,
        bool isVoiceTriggered = false
    );

    /// Synchronously or via callback request approval.
    void requestPermissionAsync(
        const QString& agentId,
        PermissionScope scope,
        const QString& targetDetails,
        bool isVoiceTriggered,
        std::function<void(bool granted)> onComplete
    );

    [[nodiscard]] std::vector<PermissionAuditEntry> auditLog() const;
    [[nodiscard]] std::vector<PermissionAuditEntry> searchAuditLog(const QString& filter) const;

    bool revokePermissionEntry(std::size_t entryId);
    void resetAllToDefault();

    [[nodiscard]] bool isVoiceConfirmationRequiredForDestructive() const;
    void setVoiceConfirmationRequiredForDestructive(bool required);

signals:
    void permissionChanged(PermissionScope scope, PermissionMode mode);
    void agentPermissionChanged(const QString& agentId, PermissionScope scope, PermissionMode mode);
    void activePermissionStatusChanged(const QString& agentId, PermissionScope scope, bool isActive);
    void auditLogUpdated();

private:
    PermissionMode defaultModeForScope(PermissionScope scope) const;
    void logAuditEntry(
        const QString& agentId,
        PermissionScope scope,
        const QString& targetDetails,
        PermissionResult result,
        PermissionMode grantedMode
    );
    void loadPermissions();
    void savePermissions();

    std::shared_ptr<config::ConfigurationManager> config_;
    mutable std::recursive_mutex mutex_;

    std::map<PermissionScope, PermissionMode> globalPermissions_;
    std::map<QString, std::map<PermissionScope, PermissionMode>> agentPermissions_;
    std::vector<PermissionAuditEntry> auditLog_;
    std::size_t nextAuditId_ = 1;

    PermissionPromptCallback promptCallback_;
    bool voiceRequireConfirmation_ = true;
};

} // namespace nexus::core::security
