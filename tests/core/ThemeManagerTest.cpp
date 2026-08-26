#include "nexus/core/theme/ThemeManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::core::theme::ColorTokens;
using nexus::core::theme::MetricTokens;
using nexus::core::theme::ThemeManager;
using nexus::core::theme::ThemeMode;

namespace {

class ThemeManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_theme_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        configPath_ = testDir_ / "config.json";

        config_ = std::make_shared<ConfigurationManager>(configPath_);
        config_->load();
    }

    void TearDown() override {
        std::filesystem::remove_all(testDir_);
    }

    std::filesystem::path testDir_;
    std::filesystem::path configPath_;
    std::shared_ptr<ConfigurationManager> config_;
};

TEST_F(ThemeManagerTest, DefaultsToDarkWhenConfigSaysDark) {
    config_->set<std::string>("ui.theme", "dark");
    config_->save();

    ThemeManager theme(config_);
    EXPECT_EQ(theme.mode(), ThemeMode::Dark);
    EXPECT_EQ(theme.resolvedMode(), ThemeMode::Dark);
}

TEST_F(ThemeManagerTest, LoadsLightFromConfig) {
    config_->set<std::string>("ui.theme", "light");
    config_->save();

    ThemeManager theme(config_);
    EXPECT_EQ(theme.mode(), ThemeMode::Light);
}

TEST_F(ThemeManagerTest, ApplyThemePersistsChoice) {
    ThemeManager theme(config_);
    theme.applyTheme(ThemeMode::Light);

    ConfigurationManager reloaded(configPath_);
    reloaded.load();
    EXPECT_EQ(reloaded.get<std::string>("ui.theme", ""), "light");
}

TEST_F(ThemeManagerTest, EmitsThemeChangedSignal) {
    ThemeManager theme(config_);

    bool signalFired = false;
    ThemeMode receivedMode = ThemeMode::Dark;
    QObject::connect(&theme, &ThemeManager::themeChanged, [&](ThemeMode mode) {
        signalFired = true;
        receivedMode = mode;
    });

    theme.applyTheme(ThemeMode::Light);

    EXPECT_TRUE(signalFired);
    EXPECT_EQ(receivedMode, ThemeMode::Light);
}

TEST_F(ThemeManagerTest, DarkAndLightProduceDifferentColors) {
    ThemeManager theme(config_);
    theme.applyTheme(ThemeMode::Dark);
    const auto darkBg = theme.colors().background;

    theme.applyTheme(ThemeMode::Light);
    const auto lightBg = theme.colors().background;

    EXPECT_NE(darkBg, lightBg);
}

TEST_F(ThemeManagerTest, HighContrastIsNeverAutoResolvedInto) {
    ThemeManager theme(config_);
    theme.applyTheme(ThemeMode::Auto);
    EXPECT_NE(theme.resolvedMode(), ThemeMode::HighContrast);
}

TEST_F(ThemeManagerTest, HighContrastModeAppliesDirectly) {
    ThemeManager theme(config_);
    theme.applyTheme(ThemeMode::HighContrast);

    EXPECT_EQ(theme.mode(), ThemeMode::HighContrast);
    EXPECT_EQ(theme.resolvedMode(), ThemeMode::HighContrast);
    EXPECT_EQ(theme.colors().background, "#000000");
    EXPECT_EQ(theme.colors().textPrimary, "#ffffff");
}

TEST_F(ThemeManagerTest, HighContrastPersistsAndReloads) {
    ThemeManager theme(config_);
    theme.applyTheme(ThemeMode::HighContrast);

    ThemeManager reloaded(config_);
    EXPECT_EQ(reloaded.mode(), ThemeMode::HighContrast);
}

TEST_F(ThemeManagerTest, DefaultFontScaleIsOne) {
    ThemeManager theme(config_);
    EXPECT_DOUBLE_EQ(theme.fontScale(), 1.0);
}

TEST_F(ThemeManagerTest, SetFontScaleUpdatesAndPersists) {
    ThemeManager theme(config_);
    theme.setFontScale(1.3);

    EXPECT_DOUBLE_EQ(theme.fontScale(), 1.3);

    ConfigurationManager reloaded(configPath_);
    reloaded.load();
    EXPECT_DOUBLE_EQ(reloaded.get<double>("ui.fontScale", 1.0), 1.3);
}

TEST_F(ThemeManagerTest, FontScaleIsClampedToRange) {
    ThemeManager theme(config_);
    theme.setFontScale(5.0);
    EXPECT_LE(theme.fontScale(), 1.6);

    theme.setFontScale(0.1);
    EXPECT_GE(theme.fontScale(), 0.8);
}

TEST_F(ThemeManagerTest, FontScaleSurvivesThemeSwitch) {
    ThemeManager theme(config_);
    theme.setFontScale(1.4);
    theme.applyTheme(ThemeMode::Light);

    EXPECT_DOUBLE_EQ(theme.fontScale(), 1.4);
}

TEST_F(ThemeManagerTest, FontScaleLoadsFromConfigOnConstruction) {
    config_->set<double>("ui.fontScale", 1.2);
    config_->save();

    ThemeManager theme(config_);
    EXPECT_DOUBLE_EQ(theme.fontScale(), 1.2);
}

TEST_F(ThemeManagerTest, SetFontScaleEmitsSignal) {
    ThemeManager theme(config_);
    bool fired = false;
    double receivedScale = 0.0;
    QObject::connect(&theme, &ThemeManager::fontScaleChanged, [&](double scale) {
        fired = true;
        receivedScale = scale;
    });

    theme.setFontScale(1.25);

    EXPECT_TRUE(fired);
    EXPECT_DOUBLE_EQ(receivedScale, 1.25);
}

TEST(ThemeStylesheetTest, BuildStylesheetIsNonEmptyAndContainsColors) {
    ColorTokens colors;
    colors.background = "#123456";
    colors.surface = "#abcdef";
    colors.surfaceElevated = "#abcdef";
    colors.border = "#000000";
    colors.textPrimary = "#ffffff";
    colors.textSecondary = "#cccccc";
    colors.accent = "#ff00ff";
    colors.accentHover = "#ff00ff";
    colors.success = "#00ff00";
    colors.warning = "#ffff00";
    colors.error = "#ff0000";
    MetricTokens metrics;

    const QString stylesheet = ThemeManager::buildStylesheet(colors, metrics);

    EXPECT_FALSE(stylesheet.isEmpty());
    EXPECT_TRUE(stylesheet.contains("#123456"));
    EXPECT_TRUE(stylesheet.contains("#ff00ff"));
}

TEST(ThemeStylesheetTest, DoesNotSuppressFocusOutlineOnSidebar) {
    ColorTokens colors;
    MetricTokens metrics;
    const QString stylesheet = ThemeManager::buildStylesheet(colors, metrics);

    // The base "QListWidget#sidebar { ... }" rule (the widget's normal,
    // non-focused state) must not blanket-disable the focus outline —
    // only a :focus-scoped rule may touch outline, and only to replace it
    // with a visible border, never to just turn it off unconditionally.
    const auto start = stylesheet.indexOf("QListWidget#sidebar {");
    ASSERT_GE(start, 0);
    const auto end = stylesheet.indexOf('}', start);
    ASSERT_GE(end, 0);
    const QString baseRuleBody = stylesheet.mid(start, end - start);

    EXPECT_FALSE(baseRuleBody.contains("outline: none"));
}

TEST(ThemeStylesheetTest, FontScaleChangesGeneratedFontSizes) {
    ColorTokens colors;
    MetricTokens baseMetrics;
    baseMetrics.fontScale = 1.0;
    MetricTokens scaledMetrics;
    scaledMetrics.fontScale = 1.5;

    const QString baseSheet = ThemeManager::buildStylesheet(colors, baseMetrics);
    const QString scaledSheet = ThemeManager::buildStylesheet(colors, scaledMetrics);

    EXPECT_TRUE(baseSheet.contains("font-size: 13px"));
    EXPECT_TRUE(scaledSheet.contains("font-size: 20px")); // round(13 * 1.5) = 20
    EXPECT_NE(baseSheet, scaledSheet);
}

} // namespace
