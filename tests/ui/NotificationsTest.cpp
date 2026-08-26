#include "nexus/ui/notifications/NotificationHistoryPanel.hpp"
#include "nexus/ui/notifications/ToastOverlay.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"
#include "nexus/core/i18n/LocalizationManager.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"

#include <gtest/gtest.h>

#include <QLabel>
#include <QListWidget>
#include <QMainWindow>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::core::i18n::LocalizationManager;
using nexus::core::notifications::NotificationCenter;
using nexus::core::notifications::NotificationLevel;
using nexus::ui::notifications::NotificationHistoryPanel;
using nexus::ui::notifications::ToastOverlay;

namespace {

TEST(ToastOverlayTest, ConstructsAndShowsToastWithoutCrashing) {
    QMainWindow host;
    auto center = std::make_shared<NotificationCenter>();

    EXPECT_NO_THROW({
        auto* overlay = new ToastOverlay(center, &host);
        (void)overlay;
        center->notify(NotificationLevel::Info, "Test", "message");
    });
}

TEST(ToastOverlayTest, SilentModeDoesNotCrashOnNotify) {
    QMainWindow host;
    auto center = std::make_shared<NotificationCenter>();
    center->setSilentMode(true);

    auto* overlay = new ToastOverlay(center, &host);
    (void)overlay;

    EXPECT_NO_THROW(center->notify(NotificationLevel::Warning, "Silent", "no toast shown"));
}

class NotificationHistoryPanelTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_notifhistory_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        config_ = std::make_shared<ConfigurationManager>(testDir_ / "config.json");
        config_->load();
        localization_ = std::make_shared<LocalizationManager>(config_);
    }

    void TearDown() override { std::filesystem::remove_all(testDir_); }

    std::filesystem::path testDir_;
    std::shared_ptr<ConfigurationManager> config_;
    std::shared_ptr<LocalizationManager> localization_;
};

TEST_F(NotificationHistoryPanelTest, ConstructsAndReflectsExistingHistory) {
    auto center = std::make_shared<NotificationCenter>();
    center->notify(NotificationLevel::Error, "Pre-existing", "already happened");

    EXPECT_NO_THROW({
        NotificationHistoryPanel panel(center, localization_);
        (void)panel;
    });
}

TEST_F(NotificationHistoryPanelTest, TimestampFormatChangesWithLocale) {
    auto center = std::make_shared<NotificationCenter>();
    center->notify(NotificationLevel::Info, "Locale Test", "checking timestamp format");

    localization_->setLocale("en");
    NotificationHistoryPanel panel(center, localization_);

    QString englishRowText;
    for (auto* label : panel.findChildren<QLabel*>()) {
        if (label->styleSheet().contains("font-size: 10px")) {
            englishRowText = label->text();
        }
    }
    ASSERT_FALSE(englishRowText.isEmpty());

    localization_->setLocale("es");
    panel.refresh();

    QString spanishRowText;
    for (auto* label : panel.findChildren<QLabel*>()) {
        if (label->styleSheet().contains("font-size: 10px")) {
            spanishRowText = label->text();
        }
    }
    ASSERT_FALSE(spanishRowText.isEmpty());

    // Not asserting a specific format (that's locale/ICU-data-dependent),
    // just that switching locale actually changed what's rendered —
    // proving the formatting genuinely goes through QLocale rather than
    // a single hardcoded format string.
    EXPECT_NE(englishRowText, spanishRowText);
}

} // namespace
