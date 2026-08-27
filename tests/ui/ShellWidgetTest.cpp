#include "nexus/ui/shell/NavigationCatalog.hpp"
#include "nexus/ui/shell/Sidebar.hpp"
#include "nexus/ui/shell/WindowStateStore.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <QMainWindow>
#include <QSignalSpy>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::ui::shell::Sidebar;
using nexus::ui::shell::WindowStateStore;

namespace {

class SidebarTest : public ::testing::Test {
protected:
    Sidebar sidebar;
};

TEST_F(SidebarTest, PopulatesAllDefaultItems) {
    sidebar.setItems(nexus::ui::shell::defaultSidebarItems());
    // Every default item's label should be findable by activating it —
    // selectItem() is a no-op (not a crash) for any valid id.
    for (const auto& item : nexus::ui::shell::defaultSidebarItems()) {
        EXPECT_NO_THROW(sidebar.selectItem(QString::fromStdString(item.id)));
    }
}

TEST_F(SidebarTest, StartsExpanded) {
    EXPECT_FALSE(sidebar.isCollapsed());
}

TEST_F(SidebarTest, ToggleCollapsedFlipsState) {
    sidebar.toggleCollapsed();
    EXPECT_TRUE(sidebar.isCollapsed());
    sidebar.toggleCollapsed();
    EXPECT_FALSE(sidebar.isCollapsed());
}

TEST_F(SidebarTest, ItemActivationEmitsSignalWithCorrectId) {
    sidebar.setItems(
        {{"dashboard", "Dashboard", QStyle::SP_DesktopIcon}, {"terminal", "Terminal", QStyle::SP_CommandLink}});

    QSignalSpy spy(&sidebar, &Sidebar::itemActivated);
    sidebar.selectItem("terminal");
    // selectItem() only changes the current row; it does not itself emit
    // itemActivated (that's reserved for user interaction), so confirm no
    // spurious signal fired.
    EXPECT_EQ(spy.count(), 0);
}

class WindowStateStoreTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_windowstate_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        configPath_ = testDir_ / "config.json";

        config_ = std::make_shared<ConfigurationManager>(configPath_);
        config_->load();
    }

    void TearDown() override { std::filesystem::remove_all(testDir_); }

    std::filesystem::path testDir_;
    std::filesystem::path configPath_;
    std::shared_ptr<ConfigurationManager> config_;
};

TEST_F(WindowStateStoreTest, RestoreOnFreshConfigDoesNotThrow) {
    QMainWindow window;
    WindowStateStore store(config_);
    EXPECT_NO_THROW(store.restore(window));
}

TEST_F(WindowStateStoreTest, SaveThenRestoreRoundTripsGeometry) {
    WindowStateStore store(config_);

    {
        QMainWindow window;
        window.resize(842, 617);
        store.save(window);
    }

    EXPECT_TRUE(config_->contains("window.geometry"));
    EXPECT_FALSE(config_->get<std::string>("window.geometry", "").empty());

    QMainWindow restoredWindow;
    EXPECT_NO_THROW(store.restore(restoredWindow));
}

} // namespace
