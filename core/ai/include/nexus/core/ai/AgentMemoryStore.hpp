#pragma once

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexus::core::database {
class DatabaseManager;
}

namespace nexus::core::ai {

struct AgentMemory {
    std::string id;
    std::string agentId;
    std::string key;
    std::string value;
    std::int64_t updatedAtEpochMs = 0;
};

struct AgentTaskStep {
    int stepNumber = 0;
    std::string description;
    std::string toolName;
    std::unordered_map<std::string, std::string> toolArgs;
    std::string status; // PENDING, RUNNING, SUCCESS, FAILED
    std::string output;
    std::string reasoningTrace;
};

struct AgentTask {
    std::string id;
    std::string agentId;
    std::string goal;
    std::string status; // PLANNING, IN_PROGRESS, COMPLETED, FAILED
    std::vector<AgentTaskStep> steps;
    std::int64_t createdAtEpochMs = 0;
    std::int64_t updatedAtEpochMs = 0;
};

class AgentMemoryStore final {
public:
    explicit AgentMemoryStore(std::shared_ptr<database::DatabaseManager> db);
    ~AgentMemoryStore() = default;

    void setMemory(const std::string& agentId, const std::string& key, const std::string& value);
    [[nodiscard]] std::optional<std::string> getMemory(const std::string& agentId, const std::string& key) const;
    [[nodiscard]] std::vector<AgentMemory> listMemories(const std::string& agentId) const;
    void clearMemory(const std::string& agentId, const std::string& key);
    void clearAllMemories(const std::string& agentId);

    void saveTask(const AgentTask& task);
    [[nodiscard]] std::optional<AgentTask> getTask(const std::string& taskId) const;
    [[nodiscard]] std::vector<AgentTask> listTasks(const std::string& agentId) const;
    void clearTasks(const std::string& agentId);

private:
    void loadFromDatabase();

    std::shared_ptr<database::DatabaseManager> db_;
    mutable std::mutex mutex_;
    std::unordered_map<std::string, std::unordered_map<std::string, AgentMemory>> memories_;
    std::unordered_map<std::string, AgentTask> tasks_;
};

} // namespace nexus::core::ai
