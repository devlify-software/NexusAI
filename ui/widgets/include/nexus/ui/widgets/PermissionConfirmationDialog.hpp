#pragma once

#include <QDialog>
#include <QLabel>
#include <QPushButton>

#include "nexus/core/security/PermissionManager.hpp"

namespace nexus::ui::widgets {

class PermissionConfirmationDialog final : public QDialog {
    Q_OBJECT

public:
    explicit PermissionConfirmationDialog(
        const QString& agentId,
        core::security::PermissionScope scope,
        const QString& targetDetails,
        bool isVoiceTriggered = false,
        QWidget* parent = nullptr
    );
    ~PermissionConfirmationDialog() override = default;

    [[nodiscard]] core::security::PermissionMode selectedMode() const { return selectedMode_; }

private:
    void buildUi(
        const QString& agentId,
        core::security::PermissionScope scope,
        const QString& targetDetails,
        bool isVoiceTriggered
    );

    core::security::PermissionMode selectedMode_ = core::security::PermissionMode::Deny;
};

} // namespace nexus::ui::widgets
