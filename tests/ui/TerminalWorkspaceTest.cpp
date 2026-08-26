#include "nexus/ui/terminal/TerminalWorkspace.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::ui::terminal::TerminalWorkspace;

namespace {

class TerminalWorkspaceTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_terminalworkspace_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        config_ = std::make_shared<ConfigurationManager>(testDir_ / "config.json");
        config_->load();
    }

    void TearDown() override { std::filesystem::remove_all(testDir_); }

    std::filesystem::path testDir_;
    std::shared_ptr<ConfigurationManager> config_;
};

TEST_F(TerminalWorkspaceTest, ConstructsWithoutCrashing) {
    EXPECT_NO_THROW({
        TerminalWorkspace workspace(config_);
        (void)workspace;
    });
}

TEST_F(TerminalWorkspaceTest, StartsWithOneTab) {
    TerminalWorkspace workspace(config_);
    auto* tabs = workspace.findChild<QTabWidget*>();
    ASSERT_NE(tabs, nullptr);
    EXPECT_EQ(tabs->count(), 1);
}

TEST_F(TerminalWorkspaceTest, NewTabButtonAddsATab) {
    TerminalWorkspace workspace(config_);
    auto* tabs = workspace.findChild<QTabWidget*>();
    auto* newTabButton = tabs->cornerWidget(Qt::TopRightCorner);
    ASSERT_NE(newTabButton, nullptr);

    qobject_cast<QPushButton*>(newTabButton)->click();

    EXPECT_EQ(tabs->count(), 2);
}

TEST_F(TerminalWorkspaceTest, ClosingATabRemovesIt) {
    TerminalWorkspace workspace(config_);
    auto* tabs = workspace.findChild<QTabWidget*>();
    qobject_cast<QPushButton*>(tabs->cornerWidget(Qt::TopRightCorner))->click();
    ASSERT_EQ(tabs->count(), 2);

    emit tabs->tabCloseRequested(1);

    EXPECT_EQ(tabs->count(), 1);
}

TEST_F(TerminalWorkspaceTest, TabBarHasContextMenuEnabled) {
    TerminalWorkspace workspace(config_);
    auto* tabs = workspace.findChild<QTabWidget*>();
    EXPECT_EQ(tabs->tabBar()->contextMenuPolicy(), Qt::CustomContextMenu);
}

} // namespace
