#include "nexus/ui/security/SecurityWorkspace.hpp"
#include "nexus/core/security/SecurityPolicyManager.hpp"
#include "nexus/core/security/PermissionManager.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QListWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QFrame>
#include <QGroupBox>
#include <QComboBox>
#include <QTabWidget>
#include <QIcon>
#include <QStyle>

namespace nexus::ui::security {

SecurityWorkspace::SecurityWorkspace(
    std::shared_ptr<core::security::SecurityPolicyManager> securityManager,
    std::shared_ptr<core::security::PermissionManager> permissionManager,
    QWidget* parent
) : QWidget(parent),
    securityManager_(std::move(securityManager)),
    permissionManager_(std::move(permissionManager)) {
    buildUi();
    refreshForbiddenRules();
    refreshPermissionsMatrix();
    refreshAuditLog();

    if (permissionManager_) {
        connect(permissionManager_.get(), &core::security::PermissionManager::auditLogUpdated,
                this, &SecurityWorkspace::refreshAuditLog);
    }
}

void SecurityWorkspace::setPermissionManager(std::shared_ptr<core::security::PermissionManager> manager) {
    permissionManager_ = std::move(manager);
    refreshPermissionsMatrix();
    refreshAuditLog();
    if (permissionManager_) {
        connect(permissionManager_.get(), &core::security::PermissionManager::auditLogUpdated,
                this, &SecurityWorkspace::refreshAuditLog);
    }
}

void SecurityWorkspace::buildUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Security Policy & Permission Governance Workspace"),
        tr("Configure explicit system permission scopes, audit agent actions, inspect path access sandbox rules, and revoke elevated privileges."),
        this);
    mainLayout->addWidget(headerWidget);

    auto* tabWidget = new QTabWidget(this);

    tabWidget->addTab(buildSandboxEvaluatorTab(), QIcon::fromTheme("security-high", style()->standardIcon(QStyle::SP_VistaShield)), tr("Policy Evaluator"));
    tabWidget->addTab(buildPermissionsMatrixTab(), QIcon::fromTheme("object-locked", style()->standardIcon(QStyle::SP_FileDialogDetailedView)), tr("Scope Permissions Matrix"));
    tabWidget->addTab(buildAuditLogTab(), QIcon::fromTheme("utilities-system-monitor", style()->standardIcon(QStyle::SP_FileDialogListView)), tr("Activity & Audit Log"));

    mainLayout->addWidget(tabWidget, 1);

    evaluateInput();
}

QWidget* SecurityWorkspace::buildSandboxEvaluatorTab() {
    auto* tab = new QWidget(this);
    auto* contentLayout = new QHBoxLayout(tab);
    contentLayout->setContentsMargins(12, 12, 12, 12);
    contentLayout->setSpacing(12);

    // Left Column: Interactive Command & Path Evaluator
    auto* evalGroup = new QGroupBox(tr("Interactive Policy Sandbox Evaluator"), tab);
    auto* evalLayout = new QVBoxLayout(evalGroup);
    evalLayout->setContentsMargins(12, 16, 12, 12);
    evalLayout->setSpacing(10);

    evalLayout->addWidget(new QLabel(tr("Test Command Line:"), evalGroup));
    commandInput_ = new QLineEdit(evalGroup);
    commandInput_->setPlaceholderText(tr("e.g., rm -rf /var/log or sudo systemctl restart nginx"));
    commandInput_->setText("rm -rf /");
    evalLayout->addWidget(commandInput_);

    evalLayout->addWidget(new QLabel(tr("Test Target File Path:"), evalGroup));
    filePathInput_ = new QLineEdit(evalGroup);
    filePathInput_->setPlaceholderText(tr("e.g., /etc/shadow or /home/user/project/build.sh"));
    filePathInput_->setText("/etc/shadow");
    evalLayout->addWidget(filePathInput_);

    auto* evalBtn = new QPushButton(tr("Evaluate Security Policy"), evalGroup);
    evalBtn->setObjectName("primaryBtn");
    connect(evalBtn, &QPushButton::clicked, this, &SecurityWorkspace::evaluateInput);
    evalLayout->addWidget(evalBtn);

    riskBadge_ = new QLabel(tr("Assessment: Critical Risk (Confirmation Required)"), evalGroup);
    riskBadge_->setStyleSheet("padding: 6px 10px; background: rgba(239, 68, 68, 0.15); color: #f87171; border: 1px solid #ef4444; border-radius: 6px; font-weight: 600; font-size: 12px;");
    evalLayout->addWidget(riskBadge_);

    evalOutput_ = new QTextEdit(evalGroup);
    evalOutput_->setReadOnly(true);
    evalLayout->addWidget(evalOutput_, 1);

    contentLayout->addWidget(evalGroup, 3);

    // Right Column: Forbidden Pattern Rules Manager
    auto* rulesGroup = new QGroupBox(tr("Forbidden Execution Rules"), tab);
    auto* rulesLayout = new QVBoxLayout(rulesGroup);
    rulesLayout->setContentsMargins(12, 16, 12, 12);
    rulesLayout->setSpacing(10);

    auto* addRuleLayout = new QHBoxLayout();
    addRuleLayout->setSpacing(8);
    newRuleInput_ = new QLineEdit(rulesGroup);
    newRuleInput_->setPlaceholderText(tr("New pattern (e.g. drop table)"));
    addRuleLayout->addWidget(newRuleInput_);

    auto* addRuleBtn = new QPushButton(tr("+ Add"), rulesGroup);
    addRuleBtn->setObjectName("successBtn");
    connect(addRuleBtn, &QPushButton::clicked, this, &SecurityWorkspace::addForbiddenRule);
    addRuleLayout->addWidget(addRuleBtn);

    rulesLayout->addLayout(addRuleLayout);

    rulesList_ = new QListWidget(rulesGroup);
    rulesLayout->addWidget(rulesList_, 1);

    contentLayout->addWidget(rulesGroup, 2);

    return tab;
}

QWidget* SecurityWorkspace::buildPermissionsMatrixTab() {
    auto* tab = new QWidget(this);
    auto* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(12);

    auto* topBar = new QHBoxLayout();
    topBar->setSpacing(10);

    topBar->addWidget(new QLabel(tr("Target Agent Profile:"), tab));
    agentSelectorCombo_ = new QComboBox(tab);
    agentSelectorCombo_->addItem(tr("Global Default Policy"), "");
    agentSelectorCombo_->addItem(tr("Agent: Jarvis Assistant"), "JarvisAssistant");
    agentSelectorCombo_->addItem(tr("Agent: Document Summarizer"), "DocSummarizer");
    agentSelectorCombo_->addItem(tr("Agent: Workspace Cleanup"), "WorkspaceCleanup");
    agentSelectorCombo_->addItem(tr("Voice Assistant"), "VoiceAssistant");
    connect(agentSelectorCombo_, &QComboBox::currentIndexChanged, this, &SecurityWorkspace::refreshPermissionsMatrix);
    topBar->addWidget(agentSelectorCombo_, 1);

    auto* resetBtn = new QPushButton(tr("Reset All Permissions to Default"), tab);
    resetBtn->setStyleSheet("background: rgba(239, 68, 68, 0.2); color: #f87171; border: 1px solid #ef4444; padding: 6px 12px; border-radius: 6px; font-weight: 600;");
    connect(resetBtn, &QPushButton::clicked, this, [this]() {
        if (permissionManager_) {
            permissionManager_->resetAllToDefault();
            refreshPermissionsMatrix();
        }
    });
    topBar->addWidget(resetBtn);

    layout->addLayout(topBar);

    matrixTable_ = new QTableWidget(tab);
    matrixTable_->setColumnCount(4);
    matrixTable_->setHorizontalHeaderLabels({tr("Category"), tr("Permission Scope"), tr("Access Mode"), tr("Description / Action")});
    matrixTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    matrixTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    matrixTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    matrixTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    layout->addWidget(matrixTable_, 1);

    return tab;
}

QWidget* SecurityWorkspace::buildAuditLogTab() {
    auto* tab = new QWidget(this);
    auto* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(12);

    auto* filterBar = new QHBoxLayout();
    filterBar->setSpacing(8);

    auditSearchInput_ = new QLineEdit(tab);
    auditSearchInput_->setPlaceholderText(tr("Search activity log by agent name, file path, command or scope..."));
    connect(auditSearchInput_, &QLineEdit::textChanged, this, &SecurityWorkspace::refreshAuditLog);
    filterBar->addWidget(auditSearchInput_, 1);

    auto* revokeBtn = new QPushButton(tr("Revoke Selected Permission"), tab);
    revokeBtn->setStyleSheet("background: #0284c7; color: #ffffff; border: none; padding: 6px 14px; border-radius: 6px; font-weight: 600;");
    connect(revokeBtn, &QPushButton::clicked, this, &SecurityWorkspace::revokeSelectedAuditEntry);
    filterBar->addWidget(revokeBtn);

    layout->addLayout(filterBar);

    auditTable_ = new QTableWidget(tab);
    auditTable_->setColumnCount(6);
    auditTable_->setHorizontalHeaderLabels({tr("ID"), tr("Timestamp"), tr("Agent / Trigger"), tr("Scope"), tr("Result"), tr("Details")});
    auditTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    auditTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    auditTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    auditTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    auditTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    auditTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    auditTable_->setSelectionBehavior(QAbstractItemView::SelectRows);

    layout->addWidget(auditTable_, 1);

    return tab;
}

void SecurityWorkspace::refreshPermissionsMatrix() {
    if (!matrixTable_) return;

    matrixTable_->setRowCount(0);

    const QString selectedAgent = agentSelectorCombo_ ? agentSelectorCombo_->currentData().toString() : "";

    const std::vector<core::security::PermissionScope> scopes = {
        core::security::PermissionScope::SystemStartup,
        core::security::PermissionScope::BackgroundTray,
        core::security::PermissionScope::Notifications,
        core::security::PermissionScope::Microphone,
        core::security::PermissionScope::Camera,
        core::security::PermissionScope::SystemStartupModify,
        core::security::PermissionScope::ReadFiles,
        core::security::PermissionScope::CreateFiles,
        core::security::PermissionScope::ModifyFiles,
        core::security::PermissionScope::DeleteFiles,
        core::security::PermissionScope::ExternalWorkspaceAccess,
        core::security::PermissionScope::RunShellCommands,
        core::security::PermissionScope::RunInstalledApps,
        core::security::PermissionScope::InstallPlugins,
        core::security::PermissionScope::ReadKnowledgeBase,
        core::security::PermissionScope::WriteKnowledgeBase,
        core::security::PermissionScope::ClearMemory,
        core::security::PermissionScope::NetworkAccess,
        core::security::PermissionScope::CreateAutomations,
        core::security::PermissionScope::ModifyAutomations,
        core::security::PermissionScope::DeleteAutomations
    };

    for (const auto scope : scopes) {
        const int row = matrixTable_->rowCount();
        matrixTable_->insertRow(row);

        const auto cat = core::security::PermissionManager::scopeCategory(scope);
        matrixTable_->setItem(row, 0, new QTableWidgetItem(core::security::PermissionManager::categoryToDisplayName(cat)));
        matrixTable_->setItem(row, 1, new QTableWidgetItem(core::security::PermissionManager::scopeToDisplayName(scope)));

        auto* modeCombo = new QComboBox(matrixTable_);
        modeCombo->addItem(tr("Always Allow"), static_cast<int>(core::security::PermissionMode::Allow));
        modeCombo->addItem(tr("Ask Each Time"), static_cast<int>(core::security::PermissionMode::Ask));
        modeCombo->addItem(tr("Always Deny"), static_cast<int>(core::security::PermissionMode::Deny));

        core::security::PermissionMode currentMode = core::security::PermissionMode::Ask;
        if (permissionManager_) {
            currentMode = selectedAgent.isEmpty()
                ? permissionManager_->globalPermission(scope)
                : permissionManager_->agentPermission(selectedAgent, scope);
        }
        modeCombo->setCurrentIndex(static_cast<int>(currentMode));

        connect(modeCombo, &QComboBox::currentIndexChanged, this, [this, selectedAgent, scope, modeCombo]() {
            if (!permissionManager_) return;
            const auto mode = static_cast<core::security::PermissionMode>(modeCombo->currentData().toInt());
            if (selectedAgent.isEmpty()) {
                permissionManager_->setGlobalPermission(scope, mode);
            } else {
                permissionManager_->setAgentPermission(selectedAgent, scope, mode);
            }
        });

        matrixTable_->setCellWidget(row, 2, modeCombo);
        matrixTable_->setItem(row, 3, new QTableWidgetItem(core::security::PermissionManager::scopeToString(scope)));
    }
}

void SecurityWorkspace::refreshAuditLog() {
    if (!auditTable_) return;

    auditTable_->setRowCount(0);
    if (!permissionManager_) return;

    const QString searchStr = auditSearchInput_ ? auditSearchInput_->text() : "";
    const auto entries = permissionManager_->searchAuditLog(searchStr);

    for (const auto& entry : entries) {
        const int row = auditTable_->rowCount();
        auditTable_->insertRow(row);

        matrixTable_->setItem(row, 0, new QTableWidgetItem(QString::number(entry.id)));
        auditTable_->setItem(row, 0, new QTableWidgetItem(QString::number(entry.id)));
        auditTable_->setItem(row, 1, new QTableWidgetItem(entry.timestamp));
        auditTable_->setItem(row, 2, new QTableWidgetItem(entry.agentId));
        auditTable_->setItem(row, 3, new QTableWidgetItem(core::security::PermissionManager::scopeToDisplayName(entry.scope)));

        QString resStr = tr("Allowed");
        if (entry.result == core::security::PermissionResult::Denied || entry.result == core::security::PermissionResult::PromptedDenied) {
            resStr = tr("Denied");
        }
        auto* resItem = new QTableWidgetItem(resStr);
        if (resStr == tr("Allowed")) {
            resItem->setForeground(QBrush(QColor("#34d399")));
        } else {
            resItem->setForeground(QBrush(QColor("#f87171")));
        }
        auditTable_->setItem(row, 4, resItem);

        auditTable_->setItem(row, 5, new QTableWidgetItem(entry.targetDetails));
    }
}

void SecurityWorkspace::revokeSelectedAuditEntry() {
    if (!auditTable_ || !permissionManager_) return;
    const int row = auditTable_->currentRow();
    if (row < 0) return;

    const auto* idItem = auditTable_->item(row, 0);
    if (!idItem) return;

    bool ok = false;
    const std::size_t id = idItem->text().toULongLong(&ok);
    if (ok) {
        permissionManager_->revokePermissionEntry(id);
        refreshPermissionsMatrix();
    }
}

void SecurityWorkspace::refreshForbiddenRules() {
    if (!rulesList_) return;
    rulesList_->clear();
    std::vector<std::string> patterns;
    if (securityManager_) {
        patterns = securityManager_->forbiddenPatterns();
    } else {
        patterns = {"rm -rf /", "dd if=", "mkfs", ":(){ :|:& };:"};
    }

    for (const auto& pat : patterns) {
        rulesList_->addItem(QString::fromStdString("[Blocked] " + pat));
    }
}

void SecurityWorkspace::addForbiddenRule() {
    if (!newRuleInput_) return;
    const QString text = newRuleInput_->text().trimmed();
    if (text.isEmpty()) return;

    if (securityManager_) {
        securityManager_->addForbiddenPattern(text.toStdString());
    }
    newRuleInput_->clear();
    refreshForbiddenRules();
}

void SecurityWorkspace::evaluateInput() {
    if (!commandInput_ || !filePathInput_ || !evalOutput_ || !riskBadge_) return;

    const std::string cmd = commandInput_->text().toStdString();
    const std::string path = filePathInput_->text().toStdString();

    core::security::PolicyCheckResult cmdRes;
    core::security::PolicyCheckResult pathRes;

    if (securityManager_) {
        cmdRes = securityManager_->evaluateCommand(cmd);
        pathRes = securityManager_->evaluateFilePath(path);
    } else {
        cmdRes.risk = core::security::PolicyRiskLevel::Critical;
        cmdRes.requiresConfirmation = true;
        cmdRes.reason = "Dangerous command pattern detected";

        pathRes.risk = core::security::PolicyRiskLevel::High;
        pathRes.requiresConfirmation = true;
        pathRes.reason = "Restricted OS system directory";
    }

    auto riskToStr = [](core::security::PolicyRiskLevel r) -> QString {
        switch (r) {
            case core::security::PolicyRiskLevel::Safe: return "Safe";
            case core::security::PolicyRiskLevel::Low: return "Low Risk";
            case core::security::PolicyRiskLevel::Medium: return "Medium Risk";
            case core::security::PolicyRiskLevel::High: return "High Risk";
            case core::security::PolicyRiskLevel::Critical: return "Critical Risk";
        }
        return "Unknown";
    };

    QString report = QString("=== SECURITY EVALUATION REPORT ===\n\n") +
                     QString("[Command Evaluation]\n") +
                     QString("Command: %1\n").arg(QString::fromStdString(cmd)) +
                     QString("Risk Level: %1\n").arg(riskToStr(cmdRes.risk)) +
                     QString("Requires Confirmation: %1\n").arg(cmdRes.requiresConfirmation ? "YES" : "NO") +
                     QString("Reason: %1\n\n").arg(QString::fromStdString(cmdRes.reason)) +
                     QString("[File Path Evaluation]\n") +
                     QString("Path: %1\n").arg(QString::fromStdString(path)) +
                     QString("Risk Level: %1\n").arg(riskToStr(pathRes.risk)) +
                     QString("Requires Confirmation: %1\n").arg(pathRes.requiresConfirmation ? "YES" : "NO") +
                     QString("Reason: %1\n").arg(QString::fromStdString(pathRes.reason));

    evalOutput_->setPlainText(report);

    if (cmdRes.risk == core::security::PolicyRiskLevel::Critical || pathRes.risk == core::security::PolicyRiskLevel::Critical) {
        riskBadge_->setText(tr("Assessment: CRITICAL RISK — Execution Blocked"));
        riskBadge_->setStyleSheet("padding: 6px 10px; background: rgba(239, 68, 68, 0.15); color: #f87171; border: 1px solid #ef4444; border-radius: 6px; font-weight: 600; font-size: 12px;");
    } else if (cmdRes.risk >= core::security::PolicyRiskLevel::Medium || pathRes.risk >= core::security::PolicyRiskLevel::Medium) {
        riskBadge_->setText(tr("Assessment: WARNING — Explicit User Confirmation Required"));
        riskBadge_->setStyleSheet("padding: 6px 10px; background: rgba(245, 158, 11, 0.15); color: #fbbf24; border: 1px solid #f59e0b; border-radius: 6px; font-weight: 600; font-size: 12px;");
    } else {
        riskBadge_->setText(tr("Assessment: SAFE — Automated Execution Allowed"));
        riskBadge_->setStyleSheet("padding: 6px 10px; background: rgba(16, 185, 129, 0.15); color: #34d399; border: 1px solid #10b981; border-radius: 6px; font-weight: 600; font-size: 12px;");
    }
}

} // namespace nexus::ui::security
