#pragma once

#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/ai/AgentMemoryStore.hpp"
#include "nexus/core/ai/AgentToolEngine.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace nexus::core::security {
class SecurityPolicyManager;
}

namespace nexus::core::ai {

using TaskProgressCallback = std::function<void(const AgentTaskStep& step, const std::string& currentReasoning)>;

class AgentExecutor final {
public:
    AgentExecutor(std::shared_ptr<AIEngine> aiEngine,
                  std::shared_ptr<AgentToolEngine> toolEngine,
                  std::shared_ptr<AgentMemoryStore> memoryStore,
                  std::shared_ptr<security::SecurityPolicyManager> securityManager);
    ~AgentExecutor() = default;

    AgentTask executeTask(const std::string& agentId,
                          const std::string& goal,
                          const std::string& preferredProvider = "",
                          TaskProgressCallback callback = nullptr);

    [[nodiscard]] std::shared_ptr<AgentMemoryStore> memoryStore() const { return memoryStore_; }

private:
    std::shared_ptr<AIEngine> aiEngine_;
    std::shared_ptr<AgentToolEngine> toolEngine_;
    std::shared_ptr<AgentMemoryStore> memoryStore_;
    std::shared_ptr<security::SecurityPolicyManager> securityManager_;
};

} // namespace nexus::core::ai
