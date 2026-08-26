#include "nexus/ui/profile/ProfilePanel.hpp"

#include "nexus/ui/profile/AvatarWidget.hpp"
#include "nexus/ui/shell/RecentCommandsPanel.hpp"

#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace nexus::ui::profile {

using core::profile::WorkspaceProfileData;

ProfilePanel::ProfilePanel(std::shared_ptr<core::profile::ProfileManager> profile,
                          std::shared_ptr<core::commands::CommandRegistry> commands,
                          QWidget* parent)
    : QWidget(parent), profile_(std::move(profile)), commands_(std::move(commands)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);

    // --- Identity row ---
    auto* identityRow = new QHBoxLayout();
    avatar_ = new AvatarWidget(this);
    identityRow->addWidget(avatar_);

    auto* identityColumn = new QVBoxLayout();
    displayNameEdit_ = new QLineEdit(this);
    displayNameEdit_->setPlaceholderText(tr("Your name"));
    displayNameEdit_->setAccessibleName(tr("Display name"));

    auto* avatarButtonsRow = new QHBoxLayout();
    auto* changeAvatarButton = new QPushButton(tr("Change Avatar…"), this);
    auto* removeAvatarButton = new QPushButton(tr("Remove Avatar"), this);
    avatarButtonsRow->addWidget(changeAvatarButton);
    avatarButtonsRow->addWidget(removeAvatarButton);
    avatarButtonsRow->addStretch(1);

    identityColumn->addWidget(displayNameEdit_);
    identityColumn->addLayout(avatarButtonsRow);
    identityRow->addLayout(identityColumn, 1);
    layout->addLayout(identityRow);

    // --- Workspace profiles ---
    auto* workspaceGroup = new QGroupBox(tr("Workspace Profiles"), this);
    auto* workspaceLayout = new QVBoxLayout(workspaceGroup);
    workspaceLayout->addWidget(new QLabel(
        tr("A workspace profile bundles your current theme, font size, language, and panel "
           "layout under one name."),
        workspaceGroup));

    workspaceProfileList_ = new QListWidget(workspaceGroup);
    workspaceProfileList_->setMaximumHeight(120);
    workspaceLayout->addWidget(workspaceProfileList_);

    auto* workspaceButtonsRow = new QHBoxLayout();
    auto* saveProfileButton = new QPushButton(tr("Save Current As…"), workspaceGroup);
    auto* loadProfileButton = new QPushButton(tr("Load Selected"), workspaceGroup);
    auto* deleteProfileButton = new QPushButton(tr("Delete Selected"), workspaceGroup);
    workspaceButtonsRow->addWidget(saveProfileButton);
    workspaceButtonsRow->addWidget(loadProfileButton);
    workspaceButtonsRow->addWidget(deleteProfileButton);
    workspaceLayout->addLayout(workspaceButtonsRow);

    layout->addWidget(workspaceGroup);

    // --- Recent activity (reuses the same widget as the docking panel) ---
    auto* activityGroup = new QGroupBox(tr("Recent Activity"), this);
    auto* activityLayout = new QVBoxLayout(activityGroup);
    activityLayout->addWidget(new ui::shell::RecentCommandsPanel(commands_, activityGroup));
    layout->addWidget(activityGroup, 1);

    auto* settingsButton = new QPushButton(tr("Go to Settings"), this);
    layout->addWidget(settingsButton);

    connect(changeAvatarButton, &QPushButton::clicked, this,
           &ProfilePanel::onChangeAvatarClicked);
    connect(removeAvatarButton, &QPushButton::clicked, this,
           &ProfilePanel::onRemoveAvatarClicked);
    connect(displayNameEdit_, &QLineEdit::editingFinished, this,
           &ProfilePanel::onDisplayNameEditingFinished);
    connect(saveProfileButton, &QPushButton::clicked, this,
           &ProfilePanel::onSaveWorkspaceProfileClicked);
    connect(loadProfileButton, &QPushButton::clicked, this,
           &ProfilePanel::onLoadWorkspaceProfileClicked);
    connect(deleteProfileButton, &QPushButton::clicked, this,
           &ProfilePanel::onDeleteWorkspaceProfileClicked);
    connect(settingsButton, &QPushButton::clicked, this,
           [this]() { emit navigateRequested("settings"); });

    refresh();
}

void ProfilePanel::refresh() {
    displayNameEdit_->setText(profile_->displayName());
    avatar_->setDisplayName(profile_->displayName());
    avatar_->setAvatarPath(profile_->avatarPath());
    refreshWorkspaceProfileList();
}

void ProfilePanel::refreshWorkspaceProfileList() {
    workspaceProfileList_->clear();
    for (const auto& name : profile_->listWorkspaceProfiles()) {
        workspaceProfileList_->addItem(name);
    }
}

void ProfilePanel::onChangeAvatarClicked() {
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Choose Avatar Image"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp)"));
    if (path.isEmpty()) {
        return;
    }
    profile_->setAvatarPath(path);
    refresh();
}

void ProfilePanel::onRemoveAvatarClicked() {
    profile_->clearAvatar();
    refresh();
}

void ProfilePanel::onDisplayNameEditingFinished() {
    profile_->setDisplayName(displayNameEdit_->text());
    avatar_->setDisplayName(displayNameEdit_->text());
}

void ProfilePanel::onSaveWorkspaceProfileClicked() {
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Save Workspace Profile"), tr("Name:"),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty()) {
        return;
    }
    emit saveCurrentAsWorkspaceProfileRequested(name.trimmed());
    refreshWorkspaceProfileList();
}

void ProfilePanel::onLoadWorkspaceProfileClicked() {
    auto* item = workspaceProfileList_->currentItem();
    if (item == nullptr) {
        return;
    }
    emit loadWorkspaceProfileRequested(item->text());
}

void ProfilePanel::onDeleteWorkspaceProfileClicked() {
    auto* item = workspaceProfileList_->currentItem();
    if (item == nullptr) {
        return;
    }
    profile_->deleteWorkspaceProfile(item->text());
    refreshWorkspaceProfileList();
}

} // namespace nexus::ui::profile
