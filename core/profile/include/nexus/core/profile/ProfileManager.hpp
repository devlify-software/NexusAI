#pragma once

#include <QObject>
#include <QString>

#include <memory>
#include <optional>
#include <vector>

#include "nexus/core/profile/WorkspaceProfileData.hpp"

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::core::profile {

/// User identity (display name, avatar) and named "workspace profile"
/// bundles, all persisted through ConfigurationManager. This class only
/// stores data — it does not know how to *apply* a workspace profile
/// (switch the theme, load a layout, etc.); that orchestration belongs to
/// whoever owns the actual Theme/Panel/Localization managers (MainWindow),
/// the same separation ConversationStore/PanelManager already follow.
class ProfileManager final : public QObject {
    Q_OBJECT

public:
    explicit ProfileManager(std::shared_ptr<core::config::ConfigurationManager> config,
                           QObject* parent = nullptr);

    [[nodiscard]] QString displayName() const { return displayName_; }
    void setDisplayName(const QString& name);

    /// Absolute path to an image file, or empty if no avatar is set.
    /// Not validated as a real/readable image here — that's the UI
    /// layer's job when it tries to actually load and display it.
    [[nodiscard]] QString avatarPath() const { return avatarPath_; }
    void setAvatarPath(const QString& path);
    void clearAvatar();

    void saveWorkspaceProfile(const WorkspaceProfileData& data);
    [[nodiscard]] std::optional<WorkspaceProfileData> loadWorkspaceProfile(
        const QString& name) const;
    [[nodiscard]] std::vector<QString> listWorkspaceProfiles() const;
    void deleteWorkspaceProfile(const QString& name);

signals:
    void displayNameChanged(QString name);
    void avatarChanged(QString path);

private:
    std::shared_ptr<core::config::ConfigurationManager> config_;
    QString displayName_;
    QString avatarPath_;
};

} // namespace nexus::core::profile
