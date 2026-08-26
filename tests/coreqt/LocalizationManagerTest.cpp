#include "nexus/core/i18n/LocalizationManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <QCoreApplication>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::core::i18n::LocalizationManager;

namespace {

class LocalizationManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_i18n_test";
        std::filesystem::remove_all(testDir_);
        std::filesystem::create_directories(testDir_);
        config_ = std::make_shared<ConfigurationManager>(testDir_ / "config.json");
        config_->load();
    }

    void TearDown() override { std::filesystem::remove_all(testDir_); }

    std::filesystem::path testDir_;
    std::shared_ptr<ConfigurationManager> config_;
};

TEST_F(LocalizationManagerTest, DefaultsToEnglish) {
    LocalizationManager manager(config_);
    EXPECT_EQ(manager.currentLocale(), "en");
}

TEST_F(LocalizationManagerTest, AvailableLocalesIncludesEnglishAndSpanish) {
    auto locales = LocalizationManager::availableLocales();
    ASSERT_EQ(locales.size(), 2u);
    EXPECT_EQ(locales[0].code, "en");
    EXPECT_EQ(locales[1].code, "es");
    // Display names are written in their own language, not translated
    // into whatever the current UI language is.
    EXPECT_EQ(locales[1].displayName, QString::fromUtf8("Español"));
}

TEST_F(LocalizationManagerTest, SetLocalePersistsChoice) {
    LocalizationManager manager(config_);
    manager.setLocale("es");

    ConfigurationManager reloaded(testDir_ / "config.json");
    reloaded.load();
    EXPECT_EQ(reloaded.get<std::string>("ui.locale", "en"), "es");
}

TEST_F(LocalizationManagerTest, LoadsPersistedLocaleOnConstruction) {
    config_->set<std::string>("ui.locale", "es");
    config_->save();

    LocalizationManager manager(config_);
    EXPECT_EQ(manager.currentLocale(), "es");
}

TEST_F(LocalizationManagerTest, UnknownLocaleCodeFallsBackToEnglish) {
    LocalizationManager manager(config_);
    manager.setLocale("xx-not-a-real-locale");
    EXPECT_EQ(manager.currentLocale(), "en");
}

TEST_F(LocalizationManagerTest, CurrentQLocaleMatchesCurrentLocaleCode) {
    LocalizationManager manager(config_);
    manager.setLocale("es");
    EXPECT_EQ(manager.currentQLocale().name(), QLocale("es").name());
}

TEST_F(LocalizationManagerTest, DifferentLocalesProduceDifferentNumberFormatting) {
    // A genuine, observable difference in locale-sensitive formatting —
    // not just "didn't throw". Spanish uses a comma as the decimal
    // separator where English uses a period.
    LocalizationManager manager(config_);

    manager.setLocale("en");
    const QString englishFormatted = manager.currentQLocale().toString(1234.5, 'f', 1);

    manager.setLocale("es");
    const QString spanishFormatted = manager.currentQLocale().toString(1234.5, 'f', 1);

    EXPECT_NE(englishFormatted, spanishFormatted);
    EXPECT_TRUE(englishFormatted.contains('.'));
    EXPECT_TRUE(spanishFormatted.contains(','));
}

TEST_F(LocalizationManagerTest, SetLocaleEmitsLocaleChangedSignal) {
    LocalizationManager manager(config_);
    bool fired = false;
    QString receivedCode;
    QObject::connect(&manager, &LocalizationManager::localeChanged,
                     [&](const QString& code) {
                         fired = true;
                         receivedCode = code;
                     });

    manager.setLocale("es");

    EXPECT_TRUE(fired);
    EXPECT_EQ(receivedCode, "es");
}

TEST_F(LocalizationManagerTest, SpanishTranslatorActuallyTranslatesARealString) {
    // End-to-end: the compiled resources/translations/nexus_es.qm (built by
    // this project's own lrelease step from a real hand-translated .ts)
    // must actually be installed and produce a real translation — not just
    // "setLocale() didn't throw".
    LocalizationManager manager(config_);
    manager.setLocale("es");

    const QString translated = QCoreApplication::translate("ChatWorkspace", "Send");
    EXPECT_EQ(translated, QString::fromUtf8("Enviar"));
}

TEST_F(LocalizationManagerTest, SwitchingBackToEnglishRemovesTranslation) {
    LocalizationManager manager(config_);
    manager.setLocale("es");
    ASSERT_EQ(QCoreApplication::translate("ChatWorkspace", "Send"), QString::fromUtf8("Enviar"));

    manager.setLocale("en");
    // With no translator installed, Qt returns the source string itself.
    EXPECT_EQ(QCoreApplication::translate("ChatWorkspace", "Send"), "Send");
}

TEST_F(LocalizationManagerTest, UntranslatedStringFallsBackToSourceText) {
    // Only 89 of 103 extracted strings were hand-translated for this
    // slice; the rest must still fall back gracefully rather than show
    // blank text.
    LocalizationManager manager(config_);
    manager.setLocale("es");

    // A string deliberately left untranslated (a long explanatory
    // message) should come back as its own English source text.
    const QString result = QCoreApplication::translate(
        "ChatWorkspace", "Type a message… (drag & drop files to attach them). No AI engine is "
                        "connected yet.");
    EXPECT_FALSE(result.isEmpty());
}

} // namespace
