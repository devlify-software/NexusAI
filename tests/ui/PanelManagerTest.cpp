#include "nexus/ui/docking/PanelManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <QLabel>
#include <QMainWindow>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::ui::docking::PanelDescriptor;
using nexus::ui::docking::PanelManager;

namespace {

class PanelManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_panelmanager_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        configPath_ = testDir_ / "config.json";

        config_ = std::make_shared<ConfigurationManager>(configPath_);
        config_->load();

        window_ = std::make_unique<QMainWindow>();
        window_->show(); // dock widgets' isVisible() depends on the ancestor
                         // chain; a real app always shows MainWindow before
                         // panels matter, so tests should too.
        manager_ = std::make_unique<PanelManager>(*window_, config_);
    }

    void TearDown() override { std::filesystem::remove_all(testDir_); }

    PanelDescriptor makePanel(std::string id) {
        return PanelDescriptor{
            std::move(id), "Test Panel", Qt::BottomDockWidgetArea,
            []() -> QWidget* { return new QLabel("content"); }};
    }

    std::filesystem::path testDir_;
    std::filesystem::path configPath_;
    std::shared_ptr<ConfigurationManager> config_;
    std::unique_ptr<QMainWindow> window_;
    std::unique_ptr<PanelManager> manager_;
};

TEST_F(PanelManagerTest, PanelStartsClosedUntilShown) {
    manager_->registerPanel(makePanel("a"));
    EXPECT_FALSE(manager_->isPanelOpen("a"));
}

TEST_F(PanelManagerTest, ShowPanelOpensIt) {
    manager_->registerPanel(makePanel("a"));
    manager_->showPanel("a");
    EXPECT_TRUE(manager_->isPanelOpen("a"));
}

TEST_F(PanelManagerTest, HidePanelClosesIt) {
    manager_->registerPanel(makePanel("a"));
    manager_->showPanel("a");
    manager_->hidePanel("a");
    EXPECT_FALSE(manager_->isPanelOpen("a"));
}

TEST_F(PanelManagerTest, TogglePanelFlipsState) {
    manager_->registerPanel(makePanel("a"));
    manager_->togglePanel("a");
    EXPECT_TRUE(manager_->isPanelOpen("a"));
    manager_->togglePanel("a");
    EXPECT_FALSE(manager_->isPanelOpen("a"));
}

TEST_F(PanelManagerTest, DuplicateIdThrows) {
    manager_->registerPanel(makePanel("a"));
    EXPECT_THROW(manager_->registerPanel(makePanel("a")), std::invalid_argument);
}

TEST_F(PanelManagerTest, IdWithDotThrows) {
    EXPECT_THROW(manager_->registerPanel(makePanel("a.b")), std::invalid_argument);
}

TEST_F(PanelManagerTest, UnregisteredPanelThrows) {
    EXPECT_THROW(manager_->showPanel("does-not-exist"), std::out_of_range);
}

TEST_F(PanelManagerTest, TabifyRequiresBothPanelsShown) {
    manager_->registerPanel(makePanel("a"));
    manager_->registerPanel(makePanel("b"));
    EXPECT_THROW(manager_->tabifyPanels("a", "b"), std::logic_error);

    manager_->showPanel("a");
    manager_->showPanel("b");
    EXPECT_NO_THROW(manager_->tabifyPanels("a", "b"));
}

TEST_F(PanelManagerTest, SaveAndLoadLayoutRoundTrips) {
    manager_->registerPanel(makePanel("a"));
    manager_->showPanel("a");
    manager_->saveLayout("default");

    EXPECT_TRUE(manager_->loadLayout("default"));
}

TEST_F(PanelManagerTest, LoadUnknownLayoutReturnsFalse) {
    EXPECT_FALSE(manager_->loadLayout("never-saved"));
}

TEST_F(PanelManagerTest, ListLayoutsReflectsSavedLayouts) {
    manager_->registerPanel(makePanel("a"));
    manager_->showPanel("a");
    manager_->saveLayout("default");
    manager_->saveLayout("coding");

    auto layouts = manager_->listLayouts();
    EXPECT_EQ(layouts.size(), 2u);
}

TEST_F(PanelManagerTest, DeleteLayoutRemovesIt) {
    manager_->registerPanel(makePanel("a"));
    manager_->showPanel("a");
    manager_->saveLayout("default");
    manager_->deleteLayout("default");

    EXPECT_FALSE(manager_->loadLayout("default"));
}

TEST_F(PanelManagerTest, ExportThenImportRoundTrips) {
    manager_->registerPanel(makePanel("a"));
    manager_->showPanel("a");
    manager_->saveLayout("default");

    const auto exportPath = testDir_ / "exported-layout.json";
    manager_->exportLayout("default", exportPath);
    EXPECT_TRUE(std::filesystem::exists(exportPath));

    manager_->importLayout(exportPath, "imported");
    EXPECT_TRUE(manager_->loadLayout("imported"));
}

TEST_F(PanelManagerTest, ExportUnknownLayoutThrows) {
    EXPECT_THROW(manager_->exportLayout("never-saved", testDir_ / "out.json"), std::out_of_range);
}

} // namespace
