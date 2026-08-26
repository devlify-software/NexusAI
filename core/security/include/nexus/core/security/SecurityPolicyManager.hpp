#pragma once

#include <string>
#include <vector>

namespace nexus::core::security {

enum class PolicyRiskLevel { Safe, Low, Medium, High, Critical };

struct PolicyCheckResult {
    PolicyRiskLevel risk = PolicyRiskLevel::Safe;
    bool requiresConfirmation = false;
    std::string reason;
};

class SecurityPolicyManager final {
public:
    SecurityPolicyManager() = default;
    ~SecurityPolicyManager() = default;

    [[nodiscard]] PolicyCheckResult evaluateCommand(const std::string& command) const;
    [[nodiscard]] PolicyCheckResult evaluateFilePath(const std::string& path) const;

    void addForbiddenPattern(const std::string& pattern);
    [[nodiscard]] std::vector<std::string> forbiddenPatterns() const;

private:
    std::vector<std::string> forbiddenPatterns_ = {"rm -rf /", "dd if=", "mkfs", ":(){ :|:& };:"};
};

} // namespace nexus::core::security
