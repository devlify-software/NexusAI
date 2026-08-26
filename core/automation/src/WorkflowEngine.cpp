#include "nexus/core/automation/WorkflowEngine.hpp"
#include "nexus/core/events/EventBus.hpp"

namespace nexus::core::automation {

WorkflowEngine::WorkflowEngine(std::shared_ptr<events::EventBus> eventBus)
    : eventBus_(std::move(eventBus)) {}

void WorkflowEngine::addRule(const WorkflowRule& rule) {
    rules_[rule.id] = rule;
    if (eventBus_ && !rule.triggerEventTopic.empty()) {
        eventBus_->subscribe<std::string>([this, id = rule.id](const std::string& payload) {
            executeRule(id, payload);
        });
    }
}

void WorkflowEngine::removeRule(const std::string& id) {
    rules_.erase(id);
}

void WorkflowEngine::setRuleEnabled(const std::string& id, bool enabled) {
    auto it = rules_.find(id);
    if (it != rules_.end()) {
        it->second.enabled = enabled;
    }
}

std::vector<std::string> WorkflowEngine::activeRuleIds() const {
    std::vector<std::string> ids;
    ids.reserve(rules_.size());
    for (const auto& [id, rule] : rules_) {
        if (rule.enabled) {
            ids.push_back(id);
        }
    }
    return ids;
}

void WorkflowEngine::executeRule(const std::string& id, const std::string& payload) {
    auto it = rules_.find(id);
    if (it != rules_.end() && it->second.enabled && it->second.action) {
        it->second.action(payload);
    }
}

} // namespace nexus::core::automation
