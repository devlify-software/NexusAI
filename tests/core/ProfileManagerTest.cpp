#include "nexus/core/profile/ProfileManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <gtest/gtest.h>

#include <QSignalSpy>

#include <filesystem>

using nexus::core::config::ConfigurationManager;
using nexus::core::profile::ProfileManager;
using nexus::core::profile::WorkspaceProfileData;

namespace {

class ProfileManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDir_ = std::filesystem::temp_directory_path() / "nexus_profile_test";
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

TEST_F(ProfileManagerTest, DefaultsToEmptyDisplayNameAndAvatar) {
    ProfileManager profile(config_);
    EXPECT_TRUE(profile.displayName().isEmpty());
    EXPECT_TRUE(profile.avatarPath().isEmpty());
}

TEST_F(ProfileManagerTest, SetDisplayNamePersists) {
    ProfileManager profile(config_);
    profile.setDisplayName("Ada Lovelace");

    ConfigurationManager reloaded(configPath_);
    reloaded.load();
    EXPECT_EQ(reloaded.get<std::string>("user.displayName", ""), "Ada Lovelace");
}

TEST_F(ProfileManagerTest, LoadsPersistedDisplayNameOnConstruction) {
    config_->set<std::string>("user.displayName", "Grace Hopper");
    config_->save();

    ProfileManager profile(config_);
    EXPECT_EQ(profile.displayName(), "Grace Hopper");
}

TEST_F(ProfileManagerTest, SetDisplayNameEmitsSignal) {
    ProfileManager profile(config_);
    bool fired = false;
    QString received;
    QObject::connect(&profile, &ProfileManager::displayNameChanged,
                     [&](const QString& name) {
                         fired = true;
                         received = name;
                     });

    profile.setDisplayName("Alan Turing");

    EXPECT_TRUE(fired);
    EXPECT_EQ(received, "Alan Turing");
}

TEST_F(ProfileManagerTest, SetAvatarPathPersistsAndEmits) {
    ProfileManager profile(config_);
    QSignalSpy spy(&profile, &ProfileManager::avatarChanged);

    profile.setAvatarPath("/home/user/avatar.png");

    EXPECT_EQ(profile.avatarPath(), "/home/user/avatar.png");
    EXPECT_EQ(spy.count(), 1);
}

TEST_F(ProfileManagerTest, ClearAvatarEmptiesPath) {
    ProfileManager profile(config_);
    profile.setAvatarPath("/some/path.png");
    profile.clearAvatar();

    EXPECT_TRUE(profile.avatarPath().isEmpty());
}

TEST_F(ProfileManagerTest, SaveAndLoadWorkspaceProfileRoundTrips) {
    ProfileManager profile(config_);
    WorkspaceProfileData data;
    data.name = "coding";
    data.layoutName = "coding_layout";
    data.themeMode = "dark";
    data.fontScale = 1.2;
    data.locale = "en";

    profile.saveWorkspaceProfile(data);
    auto loaded = profile.loadWorkspaceProfile("coding");

    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->layoutName, "coding_layout");
    EXPECT_EQ(loaded->themeMode, "dark");
    EXPECT_DOUBLE_EQ(loaded->fontScale, 1.2);
    EXPECT_EQ(loaded->locale, "en");
}

TEST_F(ProfileManagerTest, LoadUnknownWorkspaceProfileReturnsNullopt) {
    ProfileManager profile(config_);
    EXPECT_FALSE(profile.loadWorkspaceProfile("never-saved").has_value());
}

TEST_F(ProfileManagerTest, ListWorkspaceProfilesReflectsSaved) {
    ProfileManager profile(config_);
    WorkspaceProfileData a;
    a.name = "profile-a";
    WorkspaceProfileData b;
    b.name = "profile-b";
    profile.saveWorkspaceProfile(a);
    profile.saveWorkspaceProfile(b);

    auto names = profile.listWorkspaceProfiles();
    EXPECT_EQ(names.size(), 2u);
}

TEST_F(ProfileManagerTest, DeleteWorkspaceProfileRemovesIt) {
    ProfileManager profile(config_);
    WorkspaceProfileData data;
    data.name = "temp";
    profile.saveWorkspaceProfile(data);
    profile.deleteWorkspaceProfile("temp");

    EXPECT_FALSE(profile.loadWorkspaceProfile("temp").has_value());
}

} // namespace
