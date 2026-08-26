#include "nexus/core/logging/Logger.hpp"

#include <gtest/gtest.h>

#include <filesystem>

using nexus::core::logging::Logger;
using nexus::core::logging::LoggerConfig;
using nexus::core::logging::LogLevel;

namespace {

class LoggerTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_logger_test";
        std::filesystem::remove_all(testDir_);
    }

    void TearDown() override {
        std::filesystem::remove_all(testDir_);
    }

    std::filesystem::path testDir_;
};

TEST_F(LoggerTest, ConstructsAndCreatesLogDirectory) {
    LoggerConfig config;
    config.appName = "test";
    config.logDirectory = testDir_;
    config.consoleOutput = false;

    Logger logger(config);

    EXPECT_TRUE(std::filesystem::exists(testDir_));
}

TEST_F(LoggerTest, DefaultLevelIsInfo) {
    LoggerConfig config;
    config.logDirectory = testDir_;
    config.consoleOutput = false;

    Logger logger(config);

    EXPECT_EQ(logger.level(), LogLevel::Info);
}

TEST_F(LoggerTest, SetLevelUpdatesLevel) {
    LoggerConfig config;
    config.logDirectory = testDir_;
    config.consoleOutput = false;

    Logger logger(config);
    logger.setLevel(LogLevel::Debug);

    EXPECT_EQ(logger.level(), LogLevel::Debug);
}

TEST_F(LoggerTest, LoggingDoesNotThrowAtAnyLevel) {
    LoggerConfig config;
    config.logDirectory = testDir_;
    config.consoleOutput = false;

    Logger logger(config);

    EXPECT_NO_THROW(logger.trace("trace message"));
    EXPECT_NO_THROW(logger.debug("debug message"));
    EXPECT_NO_THROW(logger.info("info message"));
    EXPECT_NO_THROW(logger.warn("warn message"));
    EXPECT_NO_THROW(logger.error("error message"));
    EXPECT_NO_THROW(logger.critical("critical message"));
}

TEST_F(LoggerTest, ScopedTimerLogsOnDestruction) {
    LoggerConfig config;
    config.logDirectory = testDir_;
    config.consoleOutput = false;
    config.level = LogLevel::Debug;

    Logger logger(config);

    EXPECT_NO_THROW({
        auto timer = logger.timeScope("test operation");
        (void)timer;
    });
}

TEST_F(LoggerTest, MoveConstructionTransfersOwnership) {
    LoggerConfig config;
    config.logDirectory = testDir_;
    config.consoleOutput = false;

    Logger logger(config);
    Logger moved(std::move(logger));

    EXPECT_NO_THROW(moved.info("still works after move"));
}

} // namespace
