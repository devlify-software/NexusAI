#pragma once

#include <QWidget>
#include <memory>

namespace nexus::core::security {
class SecurityPolicyManager;
class PermissionManager;
}

QT_BEGIN_NAMESPACE
class QLineEdit;
class QListWidget;
class QTableWidget;
class QLabel;
class QPushButton;
class QTextEdit;
class QComboBox;
class QTabWidget;
QT_END_NAMESPACE

namespace nexus::ui::security {

/// SecurityWorkspace provides interactive security policy evaluation,
/// risk assessment tools, permission scope management matrix, and safety audit logging.
class SecurityWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit SecurityWorkspace(
        std::shared_ptr<core::security::SecurityPolicyManager> securityManager = nullptr,
        std::shared_ptr<core::security::PermissionManager> permissionManager = nullptr,
        QWidget* parent = nullptr
    );
    ~SecurityWorkspace() override = default;

    void setPermissionManager(std::shared_ptr<core::security::PermissionManager> manager);

private:
    void buildUi();
    QWidget* buildSandboxEvaluatorTab();
    QWidget* buildPermissionsMatrixTab();
    QWidget* buildAuditLogTab();

    void evaluateInput();
    void addForbiddenRule();
    void refreshForbiddenRules();

    void refreshPermissionsMatrix();
    void refreshAuditLog();
    void revokeSelectedAuditEntry();

    std::shared_ptr<core::security::SecurityPolicyManager> securityManager_;
    std::shared_ptr<core::security::PermissionManager> permissionManager_;

    // Evaluator Tab
    QLineEdit* commandInput_ = nullptr;
    QLineEdit* filePathInput_ = nullptr;
    QTextEdit* evalOutput_ = nullptr;
    QLineEdit* newRuleInput_ = nullptr;
    QListWidget* rulesList_ = nullptr;
    QLabel* riskBadge_ = nullptr;

    // Permissions Tab
    QComboBox* agentSelectorCombo_ = nullptr;
    QTableWidget* matrixTable_ = nullptr;

    // Audit Log Tab
    QLineEdit* auditSearchInput_ = nullptr;
    QTableWidget* auditTable_ = nullptr;
};

} // namespace nexus::ui::security
