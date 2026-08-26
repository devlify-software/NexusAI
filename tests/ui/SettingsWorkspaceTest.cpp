#include "nexus/ui/settings/SettingsWorkspace.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/i18n/LocalizationManager.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"
#include "nexus/core/theme/ThemeManager.hpp"

#include <gtest/gtest.h>

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSlider>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::core::i18n::LocalizationManager;
using nexus::core::notifications::NotificationCenter;
using nexus::core::theme::ThemeManager;
using nexus::core::theme::ThemeMode;
using nexus::ui::settings::SettingsWorkspace;

namespace {

class SettingsWorkspaceTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_settingsworkspace_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        config_ = std::make_shared<ConfigurationManager>(testDir_ / "config.json");
        config_->load();
        theme_ = std::make_shared<ThemeManager>(config_);
        localization_ = std::make_shared<LocalizationManager>(config_);
        notifications_ = std::make_shared<NotificationCenter>();
    }

    void TearDown() override { std::filesystem::remove_all(testDir_); }

    std::filesystem::path testDir_;
    std::shared_ptr<ConfigurationManager> config_;
    std::shared_ptr<ThemeManager> theme_;
    std::shared_ptr<LocalizationManager> localization_;
    std::shared_ptr<NotificationCenter> notifications_;
};

TEST_F(SettingsWorkspaceTest, ConstructsWithoutCrashing) {
    EXPECT_NO_THROW({
        SettingsWorkspace workspace(theme_, localization_, notifications_);
        (void)workspace;
    });
}

TEST_F(SettingsWorkspaceTest, ThemeComboReflectsCurrentTheme) {
    theme_->applyTheme(ThemeMode::Light);
    SettingsWorkspace workspace(theme_, localization_, notifications_);

    auto* combo = workspace.findChild<QComboBox*>();
    ASSERT_NE(combo, nullptr);
    EXPECT_EQ(combo->currentText(), "Light");
}

TEST_F(SettingsWorkspaceTest, ChangingThemeComboAppliesRealThemeChange) {
    SettingsWorkspace workspace(theme_, localization_, notifications_);
    auto* combo = workspace.findChild<QComboBox*>();
    ASSERT_NE(combo, nullptr);

    combo->setCurrentIndex(3); // "High Contrast"

    EXPECT_EQ(theme_->mode(), ThemeMode::HighContrast);
}

TEST_F(SettingsWorkspaceTest, ExternalThemeChangeUpdatesComboWithoutFeedbackLoop) {
    SettingsWorkspace workspace(theme_, localization_, notifications_);
    auto* combo = workspace.findChild<QComboBox*>();

    // Change the theme through the manager directly (as the command
    // palette would), not through the widget.
    theme_->applyTheme(ThemeMode::HighContrast);

    EXPECT_EQ(combo->currentIndex(), 3);
    // And the mode wasn't bounced back to something else by a feedback loop.
    EXPECT_EQ(theme_->mode(), ThemeMode::HighContrast);
}

TEST_F(SettingsWorkspaceTest, SilentModeCheckboxTogglesRealSetting) {
    SettingsWorkspace workspace(theme_, localization_, notifications_);
    QCheckBox* checkbox = nullptr;
    for (auto* cb : workspace.findChildren<QCheckBox*>()) {
        if (cb->text().contains("Silent mode")) {
            checkbox = cb;
            break;
        }
    }
    ASSERT_NE(checkbox, nullptr);

    checkbox->setChecked(true);

    EXPECT_TRUE(notifications_->silentMode());
}

TEST_F(SettingsWorkspaceTest, SearchFiltersOutNonMatchingSections) {
    SettingsWorkspace workspace(theme_, localization_, notifications_);
    workspace.show();

    auto* searchBox = workspace.findChild<QLineEdit*>();
    ASSERT_NE(searchBox, nullptr);
    searchBox->setText("Notifications");

    auto groups = workspace.findChildren<QGroupBox*>();
    bool foundVisibleNotifications = false;
    bool foundHiddenOther = false;
    for (auto* group : groups) {
        if (group->title() == "Notifications") {
            foundVisibleNotifications = group->isVisible();
        }
        if (group->title() == "Language") {
            foundHiddenOther = !group->isVisible();
        }
    }
    EXPECT_TRUE(foundVisibleNotifications);
    EXPECT_TRUE(foundHiddenOther);
}

TEST_F(SettingsWorkspaceTest, ClearingSearchShowsAllSectionsAgain) {
    SettingsWorkspace workspace(theme_, localization_, notifications_);
    workspace.show();

    auto* searchBox = workspace.findChild<QLineEdit*>();
    searchBox->setText("Notifications");
    searchBox->setText("");

    for (auto* group : workspace.findChildren<QGroupBox*>()) {
        EXPECT_TRUE(group->isVisible());
    }
}

TEST_F(SettingsWorkspaceTest, OpenProfilePanelButtonEmitsSignal) {
    SettingsWorkspace workspace(theme_, localization_, notifications_);
    QSignalSpy spy(&workspace, &SettingsWorkspace::openProfilePanelRequested);

    QPushButton* profileButton = nullptr;
    for (auto* button : workspace.findChildren<QPushButton*>()) {
        if (button->text() == "Open Profile Panel") {
            profileButton = button;
        }
    }
    ASSERT_NE(profileButton, nullptr);
    profileButton->click();

    EXPECT_EQ(spy.count(), 1);
}

} // namespace
