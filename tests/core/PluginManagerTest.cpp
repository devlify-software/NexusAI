#include <gtest/gtest.h>
#include "nexus/core/plugins/PluginManager.hpp"

class DummyPlugin : public nexus::core::plugins::IPlugin {
public:
    std::string name() const override { return "DummyPlugin"; }
    std::string version() const override { return "1.0.0"; }
    bool initialize() override { return true; }
    void shutdown() override {}
};

TEST(PluginManagerTest, RegisterAndRetrievePlugin) {
    nexus::core::plugins::PluginManager manager;
    auto plugin = std::make_shared<DummyPlugin>();

    EXPECT_TRUE(manager.registerPlugin(plugin));
    
    auto plugins = manager.listPlugins();
    ASSERT_EQ(plugins.size(), 1u);
    EXPECT_EQ(plugins[0].name, "DummyPlugin");
    EXPECT_EQ(plugins[0].version, "1.0.0");

    auto retrieved = manager.getPlugin("DummyPlugin");
    ASSERT_NE(retrieved, nullptr);
    EXPECT_EQ(retrieved->name(), "DummyPlugin");
}
