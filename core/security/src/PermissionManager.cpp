#include "nexus/core/security/PermissionManager.hpp"
#include "nexus/core/config/ConfigurationManager.hpp"

#include <QDateTime>
#include <QEventLoop>
#include <algorithm>

namespace nexus::core::security {

PermissionManager::PermissionManager(std::shared_ptr<config::ConfigurationManager> config, QObject* parent)
    : QObject(parent), config_(std::move(config)) {
    loadPermissions();
}

QString PermissionManager::scopeToString(PermissionScope scope) {
    switch (scope) {
        case PermissionScope::SystemStartup: return "system.startup";
        case PermissionScope::BackgroundTray: return "system.background_tray";
        case PermissionScope::Notifications: return "system.notifications";
        case PermissionScope::Microphone: return "system.microphone";
        case PermissionScope::Camera: return "system.camera";
        case PermissionScope::SystemStartupModify: return "system.startup_modify";

        case PermissionScope::ReadFiles: return "fs.read_files";
        case PermissionScope::CreateFiles: return "fs.create_files";
        case PermissionScope::ModifyFiles: return "fs.modify_files";
        case PermissionScope::DeleteFiles: return "fs.delete_files";
        case PermissionScope::ExternalWorkspaceAccess: return "fs.external_access";

        case PermissionScope::RunShellCommands: return "exec.shell_commands";
        case PermissionScope::RunInstalledApps: return "exec.installed_apps";
        case PermissionScope::InstallPlugins: return "exec.install_plugins";

        case PermissionScope::ReadKnowledgeBase: return "data.read_kb";
        case PermissionScope::WriteKnowledgeBase: return "data.write_kb";
        case PermissionScope::ClearMemory: return "data.clear_memory";
        case PermissionScope::NetworkAccess: return "data.network_access";

        case PermissionScope::CreateAutomations: return "auto.create";
        case PermissionScope::ModifyAutomations: return "auto.modify";
        case PermissionScope::DeleteAutomations: return "auto.delete";
    }
    return "unknown";
}

QString PermissionManager::scopeToDisplayName(PermissionScope scope) {
    switch (scope) {
        case PermissionScope::SystemStartup: return tr("Launch at Startup");
        case PermissionScope::BackgroundTray: return tr("Run in Background / Tray");
        case PermissionScope::Notifications: return tr("Display Desktop Notifications");
        case PermissionScope::Microphone: return tr("Microphone Audio Capture");
        case PermissionScope::Camera: return tr("Camera / Computer Vision Access");
        case PermissionScope::SystemStartupModify: return tr("Modify System Startup Entries");

        case PermissionScope::ReadFiles: return tr("Read Files & Directories");
        case PermissionScope::CreateFiles: return tr("Create New Files");
        case PermissionScope::ModifyFiles: return tr("Modify Existing Files");
        case PermissionScope::DeleteFiles: return tr("Delete Files & Workspaces");
        case PermissionScope::ExternalWorkspaceAccess: return tr("Access Paths Outside Workspace");

        case PermissionScope::RunShellCommands: return tr("Execute Shell Commands & Scripts");
        case PermissionScope::RunInstalledApps: return tr("Launch Installed System Applications");
        case PermissionScope::InstallPlugins: return tr("Install or Update Extensions");

        case PermissionScope::ReadKnowledgeBase: return tr("Read Knowledge Base & Memory");
        case PermissionScope::WriteKnowledgeBase: return tr("Write / Update Knowledge Base");
        case PermissionScope::ClearMemory: return tr("Clear Memory or Chat History");
        case PermissionScope::NetworkAccess: return tr("Access Network & Remote Endpoints");

        case PermissionScope::CreateAutomations: return tr("Create Scheduled Workflows");
        case PermissionScope::ModifyAutomations: return tr("Modify Workflows & Rules");
        case PermissionScope::DeleteAutomations: return tr("Delete Workflows & Rules");
    }
    return tr("Unknown Scope");
}

PermissionCategory PermissionManager::scopeCategory(PermissionScope scope) {
    switch (scope) {
        case PermissionScope::SystemStartup:
        case PermissionScope::BackgroundTray:
        case PermissionScope::Notifications:
        case PermissionScope::Microphone:
        case PermissionScope::Camera:
        case PermissionScope::SystemStartupModify:
            return PermissionCategory::System;

        case PermissionScope::ReadFiles:
        case PermissionScope::CreateFiles:
        case PermissionScope::ModifyFiles:
        case PermissionScope::DeleteFiles:
        case PermissionScope::ExternalWorkspaceAccess:
            return PermissionCategory::FileSystem;

        case PermissionScope::RunShellCommands:
        case PermissionScope::RunInstalledApps:
        case PermissionScope::InstallPlugins:
            return PermissionCategory::Execution;

        case PermissionScope::ReadKnowledgeBase:
        case PermissionScope::WriteKnowledgeBase:
        case PermissionScope::ClearMemory:
        case PermissionScope::NetworkAccess:
            return PermissionCategory::Data;

        case PermissionScope::CreateAutomations:
        case PermissionScope::ModifyAutomations:
        case PermissionScope::DeleteAutomations:
            return PermissionCategory::Automation;
    }
    return PermissionCategory::System;
}

QString PermissionManager::categoryToDisplayName(PermissionCategory category) {
    switch (category) {
        case PermissionCategory::System: return tr("System-Level Permissions");
        case PermissionCategory::FileSystem: return tr("File System Scopes");
        case PermissionCategory::Execution: return tr("Execution & Scripting");
        case PermissionCategory::Data: return tr("Data & Memory Privacy");
        case PermissionCategory::Automation: return tr("Automation & Workflows");
    }
    return tr("General");
}

PermissionMode PermissionManager::defaultModeForScope(PermissionScope scope) const {
    switch (scope) {
        case PermissionScope::ReadFiles:
        case PermissionScope::ReadKnowledgeBase:
        case PermissionScope::Notifications:
        case PermissionScope::BackgroundTray:
            return PermissionMode::Allow;

        default:
            return PermissionMode::Ask; // Ask each time by default for all state-modifying & destructive actions
    }
}

PermissionMode PermissionManager::globalPermission(PermissionScope scope) const {
    std::lock_guard lock(mutex_);
    auto it = globalPermissions_.find(scope);
    if (it != globalPermissions_.end()) {
        return it->second;
    }
    return defaultModeForScope(scope);
}

void PermissionManager::setGlobalPermission(PermissionScope scope, PermissionMode mode) {
    {
        std::lock_guard lock(mutex_);
        globalPermissions_[scope] = mode;
    }
    savePermissions();
    emit permissionChanged(scope, mode);
    emit auditLogUpdated();
}

PermissionMode PermissionManager::agentPermission(const QString& agentId, PermissionScope scope) const {
    std::lock_guard lock(mutex_);
    auto agentIt = agentPermissions_.find(agentId);
    if (agentIt != agentPermissions_.end()) {
        auto scopeIt = agentIt->second.find(scope);
        if (scopeIt != agentIt->second.end()) {
            return scopeIt->second;
        }
    }
    return globalPermission(scope);
}

void PermissionManager::setAgentPermission(const QString& agentId, PermissionScope scope, PermissionMode mode) {
    {
        std::lock_guard lock(mutex_);
        agentPermissions_[agentId][scope] = mode;
    }
    savePermissions();
    emit agentPermissionChanged(agentId, scope, mode);
    emit auditLogUpdated();
}

void PermissionManager::setPromptCallback(PermissionPromptCallback callback) {
    promptCallback_ = std::move(callback);
}

bool PermissionManager::checkPermission(
    const QString& agentId,
    PermissionScope scope,
    const QString& targetDetails,
    bool isVoiceTriggered
) {
    PermissionMode mode = agentPermission(agentId, scope);

    // Destructive + Voice command safety net check
    const bool isDestructive = (scope == PermissionScope::DeleteFiles ||
                                scope == PermissionScope::RunShellCommands ||
                                scope == PermissionScope::ClearMemory ||
                                scope == PermissionScope::DeleteAutomations);
    if (isVoiceTriggered && isDestructive && voiceRequireConfirmation_) {
        mode = PermissionMode::Ask;
    }

    if (mode == PermissionMode::Allow) {
        emit activePermissionStatusChanged(agentId, scope, true);
        logAuditEntry(agentId, scope, targetDetails, PermissionResult::Allowed, PermissionMode::Allow);
        emit activePermissionStatusChanged(agentId, scope, false);
        return true;
    }

    if (mode == PermissionMode::Deny) {
        logAuditEntry(agentId, scope, targetDetails, PermissionResult::Denied, PermissionMode::Deny);
        return false;
    }

    // Mode is Ask: trigger prompt if callback is set
    if (!promptCallback_) {
        logAuditEntry(agentId, scope, targetDetails, PermissionResult::Denied, PermissionMode::Ask);
        return false;
    }

    bool userApproved = false;
    bool loopFinished = false;
    QEventLoop loop;

    emit activePermissionStatusChanged(agentId, scope, true);

    promptCallback_(agentId, scope, targetDetails, [this, &userApproved, &loop, &loopFinished, agentId, scope](PermissionMode selectedMode) {
        if (selectedMode == PermissionMode::Allow) {
            userApproved = true;
        } else if (selectedMode == PermissionMode::Ask) { // Allow once
            userApproved = true;
        } else {
            userApproved = false;
            if (selectedMode == PermissionMode::Deny) {
                setAgentPermission(agentId, scope, PermissionMode::Deny);
            }
        }
        loopFinished = true;
        loop.quit();
    });

    if (!loopFinished) {
        loop.exec();
    }

    emit activePermissionStatusChanged(agentId, scope, false);

    logAuditEntry(
        agentId, scope, targetDetails,
        userApproved ? PermissionResult::PromptedAllowed : PermissionResult::PromptedDenied,
        PermissionMode::Ask
    );

    return userApproved;
}

void PermissionManager::requestPermissionAsync(
    const QString& agentId,
    PermissionScope scope,
    const QString& targetDetails,
    bool isVoiceTriggered,
    std::function<void(bool granted)> onComplete
) {
    const bool ok = checkPermission(agentId, scope, targetDetails, isVoiceTriggered);
    if (onComplete) onComplete(ok);
}

void PermissionManager::logAuditEntry(
    const QString& agentId,
    PermissionScope scope,
    const QString& targetDetails,
    PermissionResult result,
    PermissionMode grantedMode
) {
    std::lock_guard lock(mutex_);
    PermissionAuditEntry entry;
    entry.id = nextAuditId_++;
    entry.timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    entry.agentId = agentId.isEmpty() ? "NexusAssistant" : agentId;
    entry.scope = scope;
    entry.targetDetails = targetDetails;
    entry.result = result;
    entry.grantedMode = grantedMode;
    entry.revocable = (grantedMode == PermissionMode::Allow);

    auditLog_.push_back(entry);
    if (auditLog_.size() > 200) {
        auditLog_.erase(auditLog_.begin());
    }

    emit auditLogUpdated();
}

std::vector<PermissionAuditEntry> PermissionManager::auditLog() const {
    std::lock_guard lock(mutex_);
    return auditLog_;
}

std::vector<PermissionAuditEntry> PermissionManager::searchAuditLog(const QString& filter) const {
    std::lock_guard lock(mutex_);
    if (filter.trimmed().isEmpty()) return auditLog_;

    const QString lower = filter.toLower();
    std::vector<PermissionAuditEntry> results;
    for (const auto& entry : auditLog_) {
        if (entry.agentId.toLower().contains(lower) ||
            entry.targetDetails.toLower().contains(lower) ||
            scopeToDisplayName(entry.scope).toLower().contains(lower)) {
            results.push_back(entry);
        }
    }
    return results;
}

bool PermissionManager::revokePermissionEntry(std::size_t entryId) {
    std::lock_guard lock(mutex_);
    for (auto& entry : auditLog_) {
        if (entry.id == entryId) {
            entry.grantedMode = PermissionMode::Ask;
            entry.revocable = false;
            // Reset scope rule back to Ask for this agent
            agentPermissions_[entry.agentId][entry.scope] = PermissionMode::Ask;
            savePermissions();
            emit auditLogUpdated();
            return true;
        }
    }
    return false;
}

void PermissionManager::resetAllToDefault() {
    {
        std::lock_guard lock(mutex_);
        globalPermissions_.clear();
        agentPermissions_.clear();
    }
    savePermissions();
    emit auditLogUpdated();
}

bool PermissionManager::isVoiceConfirmationRequiredForDestructive() const {
    return voiceRequireConfirmation_;
}

void PermissionManager::setVoiceConfirmationRequiredForDestructive(bool required) {
    voiceRequireConfirmation_ = required;
    if (config_) {
        config_->set<bool>("security.voice_require_confirmation", required);
        config_->save();
    }
}

void PermissionManager::loadPermissions() {
    if (!config_) return;
    voiceRequireConfirmation_ = config_->get<bool>("security.voice_require_confirmation", true);
}

void PermissionManager::savePermissions() {
    if (!config_) return;
    config_->set<bool>("security.voice_require_confirmation", voiceRequireConfirmation_);
    config_->save();
}

} // namespace nexus::core::security
