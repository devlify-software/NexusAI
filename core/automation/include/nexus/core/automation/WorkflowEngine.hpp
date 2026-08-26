#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexus::core::events {
class EventBus;
}

namespace nexus::core::automation {

struct WorkflowRule {
    std::string id;
    std::string triggerEventTopic;
    std::string name;
    std::function<void(const std::string& payload)> action;
    bool enabled = true;
};

class WorkflowEngine final {
public:
    explicit WorkflowEngine(std::shared_ptr<events::EventBus> eventBus = nullptr);
    ~WorkflowEngine() = default;

    void addRule(const WorkflowRule& rule);
    void removeRule(const std::string& id);
    void setRuleEnabled(const std::string& id, bool enabled);

    [[nodiscard]] std::vector<std::string> activeRuleIds() const;
    void executeRule(const std::string& id, const std::string& payload);

private:
    std::shared_ptr<events::EventBus> eventBus_;
    std::unordered_map<std::string, WorkflowRule> rules_;
};

} // namespace nexus::core::automation
