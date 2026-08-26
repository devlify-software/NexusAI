#include "nexus/core/security/SecurityPolicyManager.hpp"

#include <algorithm>

namespace nexus::core::security {

PolicyCheckResult SecurityPolicyManager::evaluateCommand(const std::string& command) const {
    PolicyCheckResult result;

    for (const auto& pattern : forbiddenPatterns_) {
        if (command.find(pattern) != std::string::npos) {
            result.risk = PolicyRiskLevel::Critical;
            result.requiresConfirmation = true;
            result.reason = "Command contains dangerous system-level pattern: '" + pattern + "'";
            return result;
        }
    }

    if (command.find("sudo ") != std::string::npos || command.find("rm -rf") != std::string::npos) {
        result.risk = PolicyRiskLevel::High;
        result.requiresConfirmation = true;
        result.reason = "Command requests elevated system privileges or recursive deletion";
        return result;
    }

    if (command.find("chmod ") != std::string::npos || command.find("chown ") != std::string::npos) {
        result.risk = PolicyRiskLevel::Medium;
        result.requiresConfirmation = false;
        result.reason = "Command modifies file permissions";
        return result;
    }

    result.risk = PolicyRiskLevel::Safe;
    result.requiresConfirmation = false;
    result.reason = "Command is safe for auto-execution";
    return result;
}

PolicyCheckResult SecurityPolicyManager::evaluateFilePath(const std::string& path) const {
    PolicyCheckResult result;
    if (path.find("/etc/") == 0 || path.find("/sys/") == 0 || path.find("/proc/") == 0 || path.find("/dev/") == 0) {
        result.risk = PolicyRiskLevel::High;
        result.requiresConfirmation = true;
        result.reason = "File path points to sensitive OS root system directory: " + path;
        return result;
    }

    result.risk = PolicyRiskLevel::Safe;
    result.requiresConfirmation = false;
    result.reason = "File path is within user workspace";
    return result;
}

void SecurityPolicyManager::addForbiddenPattern(const std::string& pattern) {
    if (std::find(forbiddenPatterns_.begin(), forbiddenPatterns_.end(), pattern) == forbiddenPatterns_.end()) {
        forbiddenPatterns_.push_back(pattern);
    }
}

std::vector<std::string> SecurityPolicyManager::forbiddenPatterns() const {
    return forbiddenPatterns_;
}

} // namespace nexus::core::security
