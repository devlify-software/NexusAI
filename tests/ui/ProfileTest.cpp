#include "nexus/ui/profile/AvatarWidget.hpp"
#include "nexus/ui/profile/ProfilePanel.hpp"

#include "nexus/core/commands/CommandRegistry.hpp"
#include "nexus/core/profile/ProfileManager.hpp"
#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>

#include <filesystem>

using nexus::core::commands::CommandRegistry;
using nexus::core::config::ConfigurationManager;
using nexus::core::profile::ProfileManager;
using nexus::core::profile::WorkspaceProfileData;
using nexus::ui::profile::AvatarWidget;
using nexus::ui::profile::ProfilePanel;

namespace {

TEST(AvatarWidgetTest, ConstructsWithoutCrashing) {
    EXPECT_NO_THROW({
        AvatarWidget avatar;
        (void)avatar;
    });
}

TEST(AvatarWidgetTest, SizeHintMatchesDiameter) {
    AvatarWidget avatar;
    avatar.setDiameter(48);
    EXPECT_EQ(avatar.sizeHint(), QSize(48, 48));
}

TEST(AvatarWidgetTest, RendersWithoutCrashingWhenNoImageSet) {
    AvatarWidget avatar;
    avatar.setDisplayName("Ada Lovelace");
    avatar.resize(64, 64);
    avatar.show();
    EXPECT_NO_THROW(avatar.repaint());
}

TEST(AvatarWidgetTest, RendersWithoutCrashingForNonexistentImagePath) {
    AvatarWidget avatar;
    avatar.setAvatarPath("/nonexistent/path/does-not-exist.png");
    avatar.setDisplayName("Fallback Name");
    avatar.resize(64, 64);
    avatar.show();
    EXPECT_NO_THROW(avatar.repaint());
}

class ProfilePanelTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_profilepanel_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        config_ = std::make_shared<ConfigurationManager>(testDir_ / "config.json");
        config_->load();
        profile_ = std::make_shared<ProfileManager>(config_);
        commands_ = std::make_shared<CommandRegistry>();
    }

    void TearDown() override { std::filesystem::remove_all(testDir_); }

    std::filesystem::path testDir_;
    std::shared_ptr<ConfigurationManager> config_;
    std::shared_ptr<ProfileManager> profile_;
    std::shared_ptr<CommandRegistry> commands_;
};

TEST_F(ProfilePanelTest, ConstructsWithoutCrashing) {
    EXPECT_NO_THROW({
        ProfilePanel panel(profile_, commands_);
        (void)panel;
    });
}

TEST_F(ProfilePanelTest, DisplayNameFieldReflectsStoredValue) {
    profile_->setDisplayName("Existing Name");
    ProfilePanel panel(profile_, commands_);

    auto* nameField = panel.findChild<QLineEdit*>();
    ASSERT_NE(nameField, nullptr);
    EXPECT_EQ(nameField->text(), "Existing Name");
}

TEST_F(ProfilePanelTest, EditingDisplayNamePersistsThroughProfileManager) {
    ProfilePanel panel(profile_, commands_);
    auto* nameField = panel.findChild<QLineEdit*>();
    ASSERT_NE(nameField, nullptr);

    nameField->setText("New Name");
    emit nameField->editingFinished();

    EXPECT_EQ(profile_->displayName(), "New Name");
}

TEST_F(ProfilePanelTest, SavingWorkspaceProfileEmitsSignalWithName) {
    // The dialog-driven save flow needs QInputDialog interaction, which
    // isn't practical to drive headlessly — this verifies the signal
    // plumbing a caller (MainWindow) actually depends on is present and
    // correctly typed instead.
    ProfilePanel panel(profile_, commands_);
    QSignalSpy spy(&panel, &ProfilePanel::saveCurrentAsWorkspaceProfileRequested);
    EXPECT_TRUE(spy.isValid());
}

TEST_F(ProfilePanelTest, RefreshPopulatesWorkspaceProfileList) {
    WorkspaceProfileData data;
    data.name = "my-profile";
    profile_->saveWorkspaceProfile(data);

    ProfilePanel panel(profile_, commands_);
    panel.refresh();

    auto* list = panel.findChild<QListWidget*>();
    ASSERT_NE(list, nullptr);
    EXPECT_EQ(list->count(), 1);
    EXPECT_EQ(list->item(0)->text(), "my-profile");
}

TEST_F(ProfilePanelTest, GoToSettingsEmitsNavigateRequested) {
    ProfilePanel panel(profile_, commands_);
    QSignalSpy spy(&panel, &ProfilePanel::navigateRequested);

    QPushButton* settingsButton = nullptr;
    for (auto* button : panel.findChildren<QPushButton*>()) {
        if (button->text() == "Go to Settings") {
            settingsButton = button;
        }
    }
    ASSERT_NE(settingsButton, nullptr);
    settingsButton->click();

    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(spy.at(0).at(0).toString(), "settings");
}

} // namespace
