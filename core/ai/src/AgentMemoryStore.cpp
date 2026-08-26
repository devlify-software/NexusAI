#include "nexus/core/ai/AgentMemoryStore.hpp"
#include "nexus/core/database/DatabaseManager.hpp"
#include <nlohmann/json.hpp>
#include <sqlite3.h>
#include <chrono>

namespace nexus::core::ai {

using json = nlohmann::json;

namespace {
std::int64_t nowEpochMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}
} // namespace

AgentMemoryStore::AgentMemoryStore(std::shared_ptr<database::DatabaseManager> db)
    : db_(std::move(db)) {
    if (db_) {
        db_->migrate(2);
        loadFromDatabase();
    }
}

void AgentMemoryStore::loadFromDatabase() {
    if (!db_ || !db_->handle()) return;

    // Load agent memories
    const char* memSql = "SELECT id, agent_id, key, value, updated_at FROM agent_memories;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_->handle(), memSql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            AgentMemory m;
            m.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            m.agentId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            m.key = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            m.value = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            m.updatedAtEpochMs = sqlite3_column_int64(stmt, 4);

            memories_[m.agentId][m.key] = m;
        }
        sqlite3_finalize(stmt);
    }

    // Load agent tasks
    const char* taskSql = "SELECT id, agent_id, goal, status, steps_json, created_at, updated_at FROM agent_tasks;";
    if (sqlite3_prepare_v2(db_->handle(), taskSql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            AgentTask t;
            t.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            t.agentId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            t.goal = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            t.status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            t.createdAtEpochMs = sqlite3_column_int64(stmt, 5);
            t.updatedAtEpochMs = sqlite3_column_int64(stmt, 6);

            const char* stepsJson = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            if (stepsJson) {
                try {
                    auto j = json::parse(stepsJson);
                    if (j.is_array()) {
                        for (const auto& sj : j) {
                            AgentTaskStep step;
                            step.stepNumber = sj.value("stepNumber", 0);
                            step.description = sj.value("description", "");
                            step.toolName = sj.value("toolName", "");
                            step.status = sj.value("status", "PENDING");
                            step.output = sj.value("output", "");
                            step.reasoningTrace = sj.value("reasoningTrace", "");
                            if (sj.contains("toolArgs") && sj["toolArgs"].is_object()) {
                                step.toolArgs = sj["toolArgs"].get<std::unordered_map<std::string, std::string>>();
                            }
                            t.steps.push_back(step);
                        }
                    }
                } catch (...) {}
            }
            tasks_[t.id] = t;
        }
        sqlite3_finalize(stmt);
    }
}

void AgentMemoryStore::setMemory(const std::string& agentId, const std::string& key, const std::string& value) {
    std::scoped_lock lock(mutex_);
    AgentMemory m;
    m.id = agentId + ":" + key;
    m.agentId = agentId;
    m.key = key;
    m.value = value;
    m.updatedAtEpochMs = nowEpochMs();

    memories_[agentId][key] = m;

    if (db_ && db_->handle()) {
        const char* sql = "INSERT OR REPLACE INTO agent_memories (id, agent_id, key, value, updated_at) VALUES (?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, m.id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, m.agentId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, m.key.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, m.value.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 5, m.updatedAtEpochMs);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

std::optional<std::string> AgentMemoryStore::getMemory(const std::string& agentId, const std::string& key) const {
    std::scoped_lock lock(mutex_);
    auto agentIt = memories_.find(agentId);
    if (agentIt != memories_.end()) {
        auto keyIt = agentIt->second.find(key);
        if (keyIt != agentIt->second.end()) {
            return keyIt->second.value;
        }
    }
    return std::nullopt;
}

std::vector<AgentMemory> AgentMemoryStore::listMemories(const std::string& agentId) const {
    std::scoped_lock lock(mutex_);
    std::vector<AgentMemory> list;
    auto agentIt = memories_.find(agentId);
    if (agentIt != memories_.end()) {
        for (const auto& [_, mem] : agentIt->second) {
            list.push_back(mem);
        }
    }
    return list;
}

void AgentMemoryStore::clearMemory(const std::string& agentId, const std::string& key) {
    std::scoped_lock lock(mutex_);
    auto agentIt = memories_.find(agentId);
    if (agentIt != memories_.end()) {
        agentIt->second.erase(key);
    }

    if (db_ && db_->handle()) {
        const char* sql = "DELETE FROM agent_memories WHERE agent_id = ? AND key = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, agentId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, key.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

void AgentMemoryStore::clearAllMemories(const std::string& agentId) {
    std::scoped_lock lock(mutex_);
    memories_.erase(agentId);

    if (db_ && db_->handle()) {
        const char* sql = "DELETE FROM agent_memories WHERE agent_id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, agentId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

void AgentMemoryStore::saveTask(const AgentTask& task) {
    std::scoped_lock lock(mutex_);
    tasks_[task.id] = task;

    if (db_ && db_->handle()) {
        json stepsArr = json::array();
        for (const auto& s : task.steps) {
            stepsArr.push_back(json{
                {"stepNumber", s.stepNumber},
                {"description", s.description},
                {"toolName", s.toolName},
                {"toolArgs", s.toolArgs},
                {"status", s.status},
                {"output", s.output},
                {"reasoningTrace", s.reasoningTrace}
            });
        }
        std::string stepsStr = stepsArr.dump();

        const char* sql = "INSERT OR REPLACE INTO agent_tasks (id, agent_id, goal, status, steps_json, created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, task.id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, task.agentId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, task.goal.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, task.status.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 5, stepsStr.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 6, task.createdAtEpochMs);
            sqlite3_bind_int64(stmt, 7, task.updatedAtEpochMs);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

std::optional<AgentTask> AgentMemoryStore::getTask(const std::string& taskId) const {
    std::scoped_lock lock(mutex_);
    auto it = tasks_.find(taskId);
    if (it != tasks_.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::vector<AgentTask> AgentMemoryStore::listTasks(const std::string& agentId) const {
    std::scoped_lock lock(mutex_);
    std::vector<AgentTask> list;
    for (const auto& [_, task] : tasks_) {
        if (agentId.empty() || task.agentId == agentId) {
            list.push_back(task);
        }
    }
    return list;
}

void AgentMemoryStore::clearTasks(const std::string& agentId) {
    std::scoped_lock lock(mutex_);
    std::erase_if(tasks_, [&](const auto& item) { return agentId.empty() || item.second.agentId == agentId; });

    if (db_ && db_->handle()) {
        const char* sql = agentId.empty() ? "DELETE FROM agent_tasks;" : "DELETE FROM agent_tasks WHERE agent_id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            if (!agentId.empty()) {
                sqlite3_bind_text(stmt, 1, agentId.c_str(), -1, SQLITE_TRANSIENT);
            }
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

} // namespace nexus::core::ai
