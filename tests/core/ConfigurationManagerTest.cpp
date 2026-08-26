#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>

using nexus::core::config::ConfigurationError;
using nexus::core::config::ConfigurationManager;

namespace {

class ConfigurationManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_config_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        configPath_ = testDir_ / "config.json";
    }

    void TearDown() override {
        std::filesystem::remove_all(testDir_);
    }

    std::filesystem::path testDir_;
    std::filesystem::path configPath_;
};

TEST_F(ConfigurationManagerTest, LoadCreatesDefaultsWhenFileMissing) {
    ConfigurationManager manager(configPath_);
    manager.load();

    EXPECT_EQ(manager.get<std::string>("app.name", ""), "NexusAI");
    EXPECT_EQ(manager.schemaVersion(), nexus::core::config::kCurrentSchemaVersion);
}

TEST_F(ConfigurationManagerTest, SaveThenLoadRoundTrips) {
    ConfigurationManager manager(configPath_);
    manager.load();
    manager.set<std::string>("app.environment", "production");
    manager.save();

    ConfigurationManager reloaded(configPath_);
    reloaded.load();

    EXPECT_EQ(reloaded.get<std::string>("app.environment", ""), "production");
}

TEST_F(ConfigurationManagerTest, GetReturnsDefaultForMissingKey) {
    ConfigurationManager manager(configPath_);
    manager.load();

    EXPECT_EQ(manager.get<int>("nonexistent.key", 42), 42);
}

TEST_F(ConfigurationManagerTest, ContainsReflectsPresence) {
    ConfigurationManager manager(configPath_);
    manager.load();

    EXPECT_TRUE(manager.contains("app.name"));
    EXPECT_FALSE(manager.contains("app.doesNotExist"));
}

TEST_F(ConfigurationManagerTest, MalformedJsonThrowsConfigurationError) {
    std::ofstream out(configPath_);
    out << "{ this is not valid json ";
    out.close();

    ConfigurationManager manager(configPath_);
    EXPECT_THROW(manager.load(), ConfigurationError);
}

TEST_F(ConfigurationManagerTest, FutureSchemaVersionThrows) {
    std::ofstream out(configPath_);
    out << R"({"schemaVersion": 9999, "app": {"name": "x"}, "logging": {"level": "info"}, "database": {}})";
    out.close();

    ConfigurationManager manager(configPath_);
    EXPECT_THROW(manager.load(), ConfigurationError);
}

TEST_F(ConfigurationManagerTest, LegacySchemaMigratesForward) {
    std::ofstream out(configPath_);
    out << R"({"schemaVersion": 0, "app": {"name": "Legacy"}, )"
           R"("logging": {"level": "info"}, "database": {}})";
    out.close();

    ConfigurationManager manager(configPath_);
    manager.load();

    EXPECT_EQ(manager.schemaVersion(), nexus::core::config::kCurrentSchemaVersion);
    EXPECT_EQ(manager.get<std::string>("ui.theme", ""), "dark");
}

TEST_F(ConfigurationManagerTest, InvalidLoggingLevelFailsValidation) {
    std::ofstream out(configPath_);
    out << R"({"schemaVersion": 1, "app": {"name": "x"}, )"
           R"("logging": {"level": "not_a_real_level"}, "database": {}})";
    out.close();

    ConfigurationManager manager(configPath_);
    EXPECT_THROW(manager.load(), ConfigurationError);
}

TEST_F(ConfigurationManagerTest, EnvironmentVariableOverridesValue) {
#ifdef _WIN32
    _putenv_s("NEXUS_APP_NAME", "EnvOverridden");
#else
    setenv("NEXUS_APP_NAME", "EnvOverridden", 1);
#endif

    ConfigurationManager manager(configPath_);
    manager.load();

    EXPECT_EQ(manager.get<std::string>("app.name", ""), "EnvOverridden");

#ifdef _WIN32
    _putenv_s("NEXUS_APP_NAME", "");
#else
    unsetenv("NEXUS_APP_NAME");
#endif
}

TEST_F(ConfigurationManagerTest, KeysUnderReturnsChildKeys) {
    ConfigurationManager manager(configPath_);
    manager.load();
    manager.set<std::string>("layouts.default", "abc");
    manager.set<std::string>("layouts.coding", "def");

    auto keys = manager.keysUnder("layouts");
    std::sort(keys.begin(), keys.end());
    ASSERT_EQ(keys.size(), 2u);
    EXPECT_EQ(keys[0], "coding");
    EXPECT_EQ(keys[1], "default");
}

TEST_F(ConfigurationManagerTest, KeysUnderMissingSectionReturnsEmpty) {
    ConfigurationManager manager(configPath_);
    manager.load();

    EXPECT_TRUE(manager.keysUnder("nonexistent").empty());
}

TEST_F(ConfigurationManagerTest, KeysUnderNonObjectReturnsEmpty) {
    ConfigurationManager manager(configPath_);
    manager.load();

    EXPECT_TRUE(manager.keysUnder("app.name").empty()); // "name" is a string, not an object
}

TEST_F(ConfigurationManagerTest, DumpPrettyContainsKnownKeys) {
    ConfigurationManager manager(configPath_);
    manager.load();

    const auto dump = manager.dumpPretty();
    EXPECT_NE(dump.find("schemaVersion"), std::string::npos);
    EXPECT_NE(dump.find("NexusAI"), std::string::npos);
}

} // namespace
