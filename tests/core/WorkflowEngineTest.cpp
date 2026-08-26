#include <gtest/gtest.h>
#include "nexus/core/automation/WorkflowEngine.hpp"
#include "nexus/core/events/EventBus.hpp"

TEST(WorkflowEngineTest, TriggersRuleOnEvent) {
    auto bus = std::make_shared<nexus::core::events::EventBus>();
    nexus::core::automation::WorkflowEngine engine(bus);

    bool executed = false;
    nexus::core::automation::WorkflowRule rule;
    rule.id = "rule1";
    rule.name = "Auto Build Rule";
    rule.triggerEventTopic = "build.trigger";
    rule.action = [&](const std::string& p) {
        executed = (p == "now");
    };

    engine.addRule(rule);
    bus->publish(std::string("now"));

    EXPECT_TRUE(executed);
}
