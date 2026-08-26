#include "nexus/ui/automation/AutomationWorkspace.hpp"
#include "nexus/core/automation/WorkflowEngine.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QTextEdit>
#include <QFrame>
#include <QGroupBox>
#include <QDateTime>
#include <QMessageBox>

namespace nexus::ui::automation {

AutomationWorkspace::AutomationWorkspace(
    std::shared_ptr<core::automation::WorkflowEngine> workflowEngine, QWidget* parent)
    : QWidget(parent), workflowEngine_(std::move(workflowEngine)) {
    buildUi();
    refreshRules();
}

void AutomationWorkspace::buildUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Workflow Automation & Event Engine"),
        tr("Construct event-driven triggers, background cron automation tasks, and intelligent multi-step AI agent workflows."),
        this);
    mainLayout->addWidget(headerWidget);

    // Form: Create Automation Rule
    auto* addRuleGroup = new QGroupBox(tr("Create New Event Rule"), this);
    auto* formLayout = new QHBoxLayout(addRuleGroup);
    formLayout->setContentsMargins(12, 16, 12, 12);
    formLayout->setSpacing(10);

    ruleNameEdit_ = new QLineEdit(addRuleGroup);
    ruleNameEdit_->setPlaceholderText(tr("Rule Name (e.g. Auto-Format Code)"));
    formLayout->addWidget(ruleNameEdit_, 2);

    topicEdit_ = new QLineEdit(addRuleGroup);
    topicEdit_->setPlaceholderText(tr("Trigger Topic (e.g. file.saved)"));
    formLayout->addWidget(topicEdit_, 2);

    auto* addBtn = new QPushButton(tr("+ Create Rule"), addRuleGroup);
    addBtn->setObjectName("successBtn");
    connect(addBtn, &QPushButton::clicked, this, &AutomationWorkspace::addRule);
    formLayout->addWidget(addBtn, 1);

    mainLayout->addWidget(addRuleGroup);

    // Split Content: Rules Table & Real-time Execution Log
    auto* contentSplit = new QHBoxLayout();
    contentSplit->setSpacing(12);

    // Left: Active Rules Table
    auto* leftLayout = new QVBoxLayout();
    leftLayout->setSpacing(10);

    rulesTable_ = new QTableWidget(this);
    rulesTable_->setColumnCount(4);
    rulesTable_->setHorizontalHeaderLabels({tr("Rule ID"), tr("Rule Name"), tr("Trigger Topic"), tr("Status")});
    rulesTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    rulesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    rulesTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    rulesTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    rulesTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    rulesTable_->setAlternatingRowColors(true);
    rulesTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    leftLayout->addWidget(rulesTable_, 1);

    auto* tableActionLayout = new QHBoxLayout();
    tableActionLayout->setSpacing(8);
    payloadEdit_ = new QLineEdit(this);
    payloadEdit_->setPlaceholderText(tr("Test Payload (e.g. {\"file\": \"main.cpp\"})"));
    tableActionLayout->addWidget(payloadEdit_, 2);

    auto* triggerBtn = new QPushButton(tr("Fire Trigger"), this);
    triggerBtn->setObjectName("primaryBtn");
    connect(triggerBtn, &QPushButton::clicked, this, &AutomationWorkspace::triggerSelectedRule);
    tableActionLayout->addWidget(triggerBtn, 1);

    leftLayout->addLayout(tableActionLayout);
    contentSplit->addLayout(leftLayout, 3);

    // Right: Automation Execution Stream
    auto* rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(8);
    auto* logLabel = new QLabel(tr("Live Workflow Event Stream:"), this);
    logLabel->setStyleSheet("font-weight: 600; color: #9ca3af;");
    rightLayout->addWidget(logLabel);

    executionLog_ = new QTextEdit(this);
    executionLog_->setReadOnly(true);
    rightLayout->addWidget(executionLog_, 1);

    contentSplit->addLayout(rightLayout, 2);

    mainLayout->addLayout(contentSplit, 1);

    statusLabel_ = new QLabel(tr("Automation System Ready | Rules Active: 0"), this);
    statusLabel_->setStyleSheet("font-size: 11px; color: #9ca3af; font-weight: 500;");
    mainLayout->addWidget(statusLabel_);
}

void AutomationWorkspace::refreshRules() {
    rulesTable_->setRowCount(0);

    struct LocalRule {
        QString id;
        QString name;
        QString topic;
        bool enabled;
    };

    std::vector<LocalRule> rules = {
        {"rule-01", "Auto Code Formatting on Save", "file.saved", true},
        {"rule-02", "Scheduled Security Vulnerability Scan", "cron.daily", true},
        {"rule-03", "AI Summarize Git Commit Log", "git.post_commit", true},
        {"rule-04", "Notification Dispatch on Task Completion", "task.finished", false},
    };

    if (workflowEngine_) {
        for (const auto& id : workflowEngine_->activeRuleIds()) {
            rules.push_back({QString::fromStdString(id), QString::fromStdString("Engine Rule: " + id), "custom.event", true});
        }
    }

    for (const auto& r : rules) {
        int row = rulesTable_->rowCount();
        rulesTable_->insertRow(row);

        rulesTable_->setItem(row, 0, new QTableWidgetItem(r.id));
        rulesTable_->setItem(row, 1, new QTableWidgetItem(r.name));
        rulesTable_->setItem(row, 2, new QTableWidgetItem(r.topic));

        auto* statusItem = new QTableWidgetItem(r.enabled ? tr("● Active") : tr("○ Disabled"));
        statusItem->setForeground(r.enabled ? QBrush(QColor("#10b981")) : QBrush(QColor("#ef4444")));
        rulesTable_->setItem(row, 3, statusItem);
    }

    statusLabel_->setText(tr("Automation System Ready | Active Rules: %1").arg(rules.size()));
}

void AutomationWorkspace::addRule() {
    const QString name = ruleNameEdit_->text().trimmed();
    const QString topic = topicEdit_->text().trimmed();

    if (name.isEmpty() || topic.isEmpty()) {
        QMessageBox::information(this, tr("Input Required"), tr("Please provide both a Rule Name and a Trigger Topic."));
        return;
    }

    const QString ruleId = QString("rule-%1").arg(rulesTable_->rowCount() + 1, 2, 10, QChar('0'));

    if (workflowEngine_) {
        core::automation::WorkflowRule rule;
        rule.id = ruleId.toStdString();
        rule.name = name.toStdString();
        rule.triggerEventTopic = topic.toStdString();
        rule.action = [this, ruleId, name](const std::string& payload) {
            executionLog_->append(QString("[%1] Executed Rule [%2] (%3): Payload = %4")
                                     .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                                     .arg(ruleId)
                                     .arg(name)
                                     .arg(QString::fromStdString(payload)));
        };
        workflowEngine_->addRule(rule);
    }

    executionLog_->append(QString("[%1] Registered workflow rule: %2 on topic [%3]")
                             .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                             .arg(name)
                             .arg(topic));

    ruleNameEdit_->clear();
    topicEdit_->clear();
    refreshRules();
}

void AutomationWorkspace::triggerSelectedRule() {
    int currentRow = rulesTable_->currentRow();
    if (currentRow < 0) {
        QMessageBox::information(this, tr("Select Rule"), tr("Please select a rule from the table to fire its trigger."));
        return;
    }

    const QString id = rulesTable_->item(currentRow, 0)->text();
    const QString name = rulesTable_->item(currentRow, 1)->text();
    const QString payload = payloadEdit_->text().isEmpty() ? "{ \"status\": \"triggered_manually\" }" : payloadEdit_->text();

    if (workflowEngine_ && workflowEngine_->activeRuleIds().size() > 0) {
        workflowEngine_->executeRule(id.toStdString(), payload.toStdString());
    }

    executionLog_->append(QString("[%1] 🚀 FIRED RULE [%2] (%3)\n    Payload: %4")
                             .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                             .arg(id)
                             .arg(name)
                             .arg(payload));
}

void AutomationWorkspace::toggleSelectedRule() {
    int currentRow = rulesTable_->currentRow();
    if (currentRow < 0) return;

    auto* statusItem = rulesTable_->item(currentRow, 3);
    if (!statusItem) return;

    bool isActive = statusItem->text().contains("Active");
    if (isActive) {
        statusItem->setText(tr("○ Disabled"));
        statusItem->setForeground(QBrush(QColor("#ef4444")));
    } else {
        statusItem->setText(tr("● Active"));
        statusItem->setForeground(QBrush(QColor("#10b981")));
    }
}

} // namespace nexus::ui::automation
