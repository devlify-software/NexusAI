#include <gtest/gtest.h>
#include "nexus/core/security/SecurityPolicyManager.hpp"

TEST(SecurityPolicyManagerTest, EvaluatesSafeCommand) {
    nexus::core::security::SecurityPolicyManager manager;
    auto res = manager.evaluateCommand("ls -la");
    EXPECT_EQ(res.risk, nexus::core::security::PolicyRiskLevel::Safe);
    EXPECT_FALSE(res.requiresConfirmation);
}

TEST(SecurityPolicyManagerTest, FlagsCriticalCommand) {
    nexus::core::security::SecurityPolicyManager manager;
    auto res = manager.evaluateCommand("rm -rf /");
    EXPECT_EQ(res.risk, nexus::core::security::PolicyRiskLevel::Critical);
    EXPECT_TRUE(res.requiresConfirmation);
}
