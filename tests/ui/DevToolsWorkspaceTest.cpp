#include "nexus/ui/devtools/DevToolsWorkspace.hpp"

#include "nexus/core/commands/CommandRegistry.hpp"
#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <filesystem>

using nexus::core::commands::CommandRegistry;
using nexus::core::config::ConfigurationManager;
using nexus::ui::devtools::DevToolsWorkspace;

namespace {

TEST(DevToolsWorkspaceTest, ConstructsWithoutCrashing) {
    const auto testDir = std::filesystem::temp_directory_path() / "nexus_devtools_test";
    std::filesystem::remove_all(testDir);
    std::filesystem::create_directories(testDir);
    const auto configPath = testDir / "config.json";

    auto config = std::make_shared<ConfigurationManager>(configPath);
    config->load();
    auto commands = std::make_shared<CommandRegistry>();

    EXPECT_NO_THROW({
        DevToolsWorkspace workspace(config, commands);
        (void)workspace;
    });

    std::filesystem::remove_all(testDir);
}

} // namespace
