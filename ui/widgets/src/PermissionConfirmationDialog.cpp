#include "nexus/ui/widgets/PermissionConfirmationDialog.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QStyle>

namespace nexus::ui::widgets {

PermissionConfirmationDialog::PermissionConfirmationDialog(
    const QString& agentId,
    core::security::PermissionScope scope,
    const QString& targetDetails,
    bool isVoiceTriggered,
    QWidget* parent
) : QDialog(parent) {
    setWindowTitle(tr("Security Permission Request"));
    setFixedSize(480, 320);
    setModal(true);

    buildUi(agentId, scope, targetDetails, isVoiceTriggered);
}

void PermissionConfirmationDialog::buildUi(
    const QString& agentId,
    core::security::PermissionScope scope,
    const QString& targetDetails,
    bool isVoiceTriggered
) {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(14);

    // Title / Header
    auto* headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(10);

    auto* iconLabel = new QLabel(this);
    iconLabel->setPixmap(style()->standardIcon(QStyle::SP_VistaShield).pixmap(28, 28));
    headerLayout->addWidget(iconLabel);

    auto* titleLabel = new QLabel(tr("Permission Required"), this);
    titleLabel->setStyleSheet("font-weight: 700; font-size: 18px; color: #f8fafc;");
    headerLayout->addWidget(titleLabel, 1);

    mainLayout->addLayout(headerLayout);

    // Details box
    auto* detailsFrame = new QFrame(this);
    detailsFrame->setStyleSheet("background: rgba(30, 41, 59, 0.7); border: 1px solid #334155; border-radius: 8px; padding: 12px;");
    auto* detailsLayout = new QVBoxLayout(detailsFrame);
    detailsLayout->setSpacing(6);

    auto* agentBadge = new QLabel(
        QString(tr("Trigger: %1")).arg(agentId.isEmpty() ? tr("Autonomous Agent") : agentId),
        detailsFrame
    );
    agentBadge->setStyleSheet("font-weight: 600; color: #38bdf8; font-size: 13px;");
    detailsLayout->addWidget(agentBadge);

    auto* scopeLabel = new QLabel(
        QString(tr("Requested Scope: %1")).arg(core::security::PermissionManager::scopeToDisplayName(scope)),
        detailsFrame
    );
    scopeLabel->setStyleSheet("font-weight: 600; color: #e2e8f0; font-size: 13px;");
    detailsLayout->addWidget(scopeLabel);

    auto* targetLabel = new QLabel(
        QString(tr("Target: %1")).arg(targetDetails.isEmpty() ? tr("State modification") : targetDetails),
        detailsFrame
    );
    targetLabel->setWordWrap(true);
    targetLabel->setStyleSheet("color: #94a3b8; font-size: 12px; font-family: monospace;");
    detailsLayout->addWidget(targetLabel);

    if (isVoiceTriggered) {
        auto* voiceNotice = new QLabel(tr("Spoken Command: Say 'Yes' to confirm or click an option below."), detailsFrame);
        voiceNotice->setStyleSheet("color: #fbbf24; font-size: 12px; font-weight: 600; margin-top: 4px;");
        detailsLayout->addWidget(voiceNotice);
    }

    mainLayout->addWidget(detailsFrame, 1);

    // Action buttons
    auto* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(8);

    auto* denyBtn = new QPushButton(tr("Deny"), this);
    denyBtn->setStyleSheet("background: rgba(239, 68, 68, 0.15); color: #f87171; border: 1px solid #ef4444; padding: 8px 16px; border-radius: 6px; font-weight: 600;");
    connect(denyBtn, &QPushButton::clicked, this, [this]() {
        selectedMode_ = core::security::PermissionMode::Deny;
        reject();
    });
    btnLayout->addWidget(denyBtn);

    btnLayout->addStretch();

    auto* allowOnceBtn = new QPushButton(tr("Allow Once"), this);
    allowOnceBtn->setStyleSheet("background: #334155; color: #f8fafc; border: 1px solid #475569; padding: 8px 16px; border-radius: 6px; font-weight: 600;");
    connect(allowOnceBtn, &QPushButton::clicked, this, [this]() {
        selectedMode_ = core::security::PermissionMode::Ask; // Allow once
        accept();
    });
    btnLayout->addWidget(allowOnceBtn);

    auto* alwaysAllowBtn = new QPushButton(tr("Always Allow"), this);
    alwaysAllowBtn->setStyleSheet("background: #0284c7; color: #ffffff; border: none; padding: 8px 16px; border-radius: 6px; font-weight: 600;");
    connect(alwaysAllowBtn, &QPushButton::clicked, this, [this]() {
        selectedMode_ = core::security::PermissionMode::Allow;
        accept();
    });
    btnLayout->addWidget(alwaysAllowBtn);

    mainLayout->addLayout(btnLayout);
}

} // namespace nexus::ui::widgets
