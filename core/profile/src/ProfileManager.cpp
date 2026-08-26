#include "nexus/core/profile/ProfileManager.hpp"

#include "nexus/core/config/ConfigurationManager.hpp"

#include <nlohmann/json.hpp>

namespace nexus::core::profile {

using nlohmann::json;

ProfileManager::ProfileManager(std::shared_ptr<core::config::ConfigurationManager> config,
                               QObject* parent)
    : QObject(parent), config_(std::move(config)) {
    displayName_ = QString::fromStdString(config_->get<std::string>("user.displayName", ""));
    avatarPath_ = QString::fromStdString(config_->get<std::string>("user.avatarPath", ""));
}

void ProfileManager::setDisplayName(const QString& name) {
    displayName_ = name;
    config_->set<std::string>("user.displayName", name.toStdString());
    config_->save();
    emit displayNameChanged(displayName_);
}

void ProfileManager::setAvatarPath(const QString& path) {
    avatarPath_ = path;
    config_->set<std::string>("user.avatarPath", path.toStdString());
    config_->save();
    emit avatarChanged(avatarPath_);
}

void ProfileManager::clearAvatar() {
    setAvatarPath(QString());
}

void ProfileManager::saveWorkspaceProfile(const WorkspaceProfileData& data) {
    const json document{
        {"layoutName", data.layoutName},
        {"themeMode", data.themeMode},
        {"fontScale", data.fontScale},
        {"locale", data.locale},
    };
    config_->set<std::string>("workspaceProfiles." + data.name, document.dump());
    config_->save();
}

std::optional<WorkspaceProfileData> ProfileManager::loadWorkspaceProfile(
    const QString& name) const {
    const auto raw = config_->get<std::string>("workspaceProfiles." + name.toStdString(), "");
    if (raw.empty()) {
        return std::nullopt;
    }

    try {
        const auto document = json::parse(raw);
        WorkspaceProfileData data;
        data.name = name.toStdString();
        data.layoutName = document.value("layoutName", "");
        data.themeMode = document.value("themeMode", "dark");
        data.fontScale = document.value("fontScale", 1.0);
        data.locale = document.value("locale", "en");
        return data;
    } catch (const json::parse_error&) {
        return std::nullopt;
    }
}

std::vector<QString> ProfileManager::listWorkspaceProfiles() const {
    std::vector<QString> names;
    for (const auto& name : config_->keysUnder("workspaceProfiles")) {
        if (!config_->get<std::string>("workspaceProfiles." + name, "").empty()) {
            names.push_back(QString::fromStdString(name));
        }
    }
    return names;
}

void ProfileManager::deleteWorkspaceProfile(const QString& name) {
    config_->set<std::string>("workspaceProfiles." + name.toStdString(), std::string());
    config_->save();
}

} // namespace nexus::core::profile
