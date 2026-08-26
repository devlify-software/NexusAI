#pragma once

#include <QWidget>

#include <memory>

#include "nexus/core/commands/CommandRegistry.hpp"
#include "nexus/core/profile/ProfileManager.hpp"

QT_BEGIN_NAMESPACE
class QLineEdit;
class QListWidget;
class QListWidgetItem;
QT_END_NAMESPACE

namespace nexus::ui::profile {

class AvatarWidget;

/// The user profile panel: avatar + display name (both editable),
/// "workspace profiles" (named bundles of theme/font-scale/locale/layout —
/// see core::profile::WorkspaceProfileData), and recent command activity.
///
/// This panel does not itself know how to *apply* a workspace profile —
/// it only asks ProfileManager for the stored data and emits
/// loadWorkspaceProfileRequested(name)/saveCurrentAsWorkspaceProfileRequested(name)
/// for whoever owns the actual Theme/Panel/Localization managers
/// (MainWindow) to act on, the same separation the rest of this codebase
/// follows (e.g. DashboardPage's navigateRequested).
class ProfilePanel final : public QWidget {
    Q_OBJECT

public:
    ProfilePanel(std::shared_ptr<core::profile::ProfileManager> profile,
                std::shared_ptr<core::commands::CommandRegistry> commands,
                QWidget* parent = nullptr);

public slots:
    void refresh();

signals:
    void navigateRequested(QString itemId);
    void saveCurrentAsWorkspaceProfileRequested(QString name);
    void loadWorkspaceProfileRequested(QString name);

private slots:
    void onChangeAvatarClicked();
    void onRemoveAvatarClicked();
    void onDisplayNameEditingFinished();
    void onSaveWorkspaceProfileClicked();
    void onLoadWorkspaceProfileClicked();
    void onDeleteWorkspaceProfileClicked();

private:
    void refreshWorkspaceProfileList();

    std::shared_ptr<core::profile::ProfileManager> profile_;
    std::shared_ptr<core::commands::CommandRegistry> commands_;

    AvatarWidget* avatar_ = nullptr;
    QLineEdit* displayNameEdit_ = nullptr;
    QListWidget* workspaceProfileList_ = nullptr;
};

} // namespace nexus::ui::profile
