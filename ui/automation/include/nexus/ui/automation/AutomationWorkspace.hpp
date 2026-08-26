#pragma once

#include <QWidget>
#include <memory>

namespace nexus::core::automation {
class WorkflowEngine;
}

QT_BEGIN_NAMESPACE
class QLineEdit;
class QTableWidget;
class QLabel;
class QPushButton;
class QComboBox;
class QTextEdit;
QT_END_NAMESPACE

namespace nexus::ui::automation {

/// AutomationWorkspace allows users to configure automated event triggers,
/// rule workflows, scheduled cron tasks, and action pipelines.
class AutomationWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit AutomationWorkspace(std::shared_ptr<core::automation::WorkflowEngine> workflowEngine = nullptr,
                                QWidget* parent = nullptr);
    ~AutomationWorkspace() override = default;

private:
    void buildUi();
    void refreshRules();
    void addRule();
    void triggerSelectedRule();
    void toggleSelectedRule();

    std::shared_ptr<core::automation::WorkflowEngine> workflowEngine_;

    QLineEdit* ruleNameEdit_ = nullptr;
    QLineEdit* topicEdit_ = nullptr;
    QLineEdit* payloadEdit_ = nullptr;
    QTableWidget* rulesTable_ = nullptr;
    QTextEdit* executionLog_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace nexus::ui::automation
