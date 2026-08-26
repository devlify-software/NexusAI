#include <gtest/gtest.h>

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/security/PermissionManager.hpp"

#include <QCoreApplication>
#include <memory>

using namespace nexus::core::security;
using namespace nexus::core::config;

class PermissionManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        int argc = 0;
        if (!QCoreApplication::instance()) {
            app_ = new QCoreApplication(argc, nullptr);
        }
        config_ = std::make_shared<ConfigurationManager>("test_config.json", nullptr);
        pm_ = std::make_unique<PermissionManager>(config_);
    }

    QCoreApplication* app_ = nullptr;
    std::shared_ptr<ConfigurationManager> config_;
    std::unique_ptr<PermissionManager> pm_;
};

TEST_F(PermissionManagerTest, DefaultPermissionModes) {
    EXPECT_EQ(pm_->globalPermission(PermissionScope::ReadFiles), PermissionMode::Allow);
    EXPECT_EQ(pm_->globalPermission(PermissionScope::RunShellCommands), PermissionMode::Ask);
    EXPECT_EQ(pm_->globalPermission(PermissionScope::DeleteFiles), PermissionMode::Ask);
}

TEST_F(PermissionManagerTest, GlobalAndAgentOverrides) {
    pm_->setGlobalPermission(PermissionScope::RunShellCommands, PermissionMode::Deny);
    EXPECT_EQ(pm_->globalPermission(PermissionScope::RunShellCommands), PermissionMode::Deny);

    // Agent inherits global if not explicitly set
    EXPECT_EQ(pm_->agentPermission("JarvisAgent", PermissionScope::RunShellCommands), PermissionMode::Deny);

    // Explicit agent override
    pm_->setAgentPermission("JarvisAgent", PermissionScope::RunShellCommands, PermissionMode::Allow);
    EXPECT_EQ(pm_->agentPermission("JarvisAgent", PermissionScope::RunShellCommands), PermissionMode::Allow);
    EXPECT_EQ(pm_->globalPermission(PermissionScope::RunShellCommands), PermissionMode::Deny);
}

TEST_F(PermissionManagerTest, CheckAllowedPermissionLogsAudit) {
    pm_->setGlobalPermission(PermissionScope::ReadFiles, PermissionMode::Allow);
    const bool granted = pm_->checkPermission("TestAgent", PermissionScope::ReadFiles, "/path/to/file.txt");
    EXPECT_TRUE(granted);

    const auto log = pm_->auditLog();
    ASSERT_FALSE(log.empty());
    EXPECT_EQ(log.back().agentId, "TestAgent");
    EXPECT_EQ(log.back().result, PermissionResult::Allowed);
}

TEST_F(PermissionManagerTest, CheckPromptCallbackExecution) {
    bool callbackInvoked = false;
    pm_->setPromptCallback([&](
        const QString& agentId,
        PermissionScope scope,
        const QString& details,
        std::function<void(PermissionMode mode)> response
    ) {
        Q_UNUSED(details);
        callbackInvoked = true;
        EXPECT_EQ(agentId, "VoiceAgent");
        EXPECT_EQ(scope, PermissionScope::DeleteFiles);
        response(PermissionMode::Allow);
    });

    const bool result = pm_->checkPermission("VoiceAgent", PermissionScope::DeleteFiles, "config.json");
    EXPECT_TRUE(callbackInvoked);
    EXPECT_TRUE(result);
}

TEST_F(PermissionManagerTest, RevokePermission) {
    const bool granted = pm_->checkPermission("AgentA", PermissionScope::ReadFiles, "/data/report.pdf");
    EXPECT_TRUE(granted);
    const auto logBefore = pm_->auditLog();
    ASSERT_FALSE(logBefore.empty());

    const std::size_t id = logBefore.back().id;
    const bool revoked = pm_->revokePermissionEntry(id);
    EXPECT_TRUE(revoked);

    const auto logAfter = pm_->auditLog();
    EXPECT_EQ(logAfter.back().grantedMode, PermissionMode::Ask);
}
