#include "nexus/ui/agents/AgentsWorkspace.hpp"
#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/ai/AgentExecutor.hpp"
#include "nexus/core/ai/AgentMemoryStore.hpp"
#include "nexus/core/ai/AgentToolEngine.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QComboBox>
#include <QDateTime>
#include <QFrame>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>

namespace nexus::ui::agents {

AgentsWorkspace::AgentsWorkspace(std::shared_ptr<core::ai::AIEngine> aiEngine,
                                 std::shared_ptr<core::ai::AgentMemoryStore> memoryStore,
                                 QWidget* parent)
    : QWidget(parent),
      aiEngine_(std::move(aiEngine)),
      memoryStore_(std::move(memoryStore)),
      // Reuse AIEngine's shared tool registry rather than building a
      // separate one — otherwise tools registered elsewhere against
      // aiEngine_->toolEngine() (e.g. set_reminder/remember_fact in
      // Application::bootstrap) would silently never reach the agents
      // this workspace actually runs. Only falls back to a fresh, empty
      // engine when constructed without an AIEngine at all (e.g. in a
      // test harness).
      toolEngine_(aiEngine_ && aiEngine_->toolEngine() ? aiEngine_->toolEngine()
                                                       : std::make_shared<core::ai::AgentToolEngine>()) {
    executor_ = std::make_unique<core::ai::AgentExecutor>(aiEngine_, toolEngine_, memoryStore_, nullptr);
    buildUi();
    refreshAgentsAndTools();
    refreshAgentMemories();
}

void AgentsWorkspace::buildUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Autonomous AI Agents & Multi-Step Reasoning"),
        tr("Orchestrate multi-step AI agents with visible step progress, permission-gated tools, reasoning traces, and persistent memory."),
        this);
    mainLayout->addWidget(headerWidget);

    // Agent Selection & Task Dispatch Group
    auto* taskGroup = new QGroupBox(tr("Dispatch Autonomous Agent Task"), this);
    auto* taskLayout = new QHBoxLayout(taskGroup);
    taskLayout->setContentsMargins(12, 16, 12, 12);
    taskLayout->setSpacing(10);

    agentSelect_ = new QComboBox(taskGroup);
    agentSelect_->addItems({tr("Auto-Dev Coding Agent"), tr("Research & Search Agent"), tr("System Admin Agent"), tr("Code Audit Agent")});
    taskLayout->addWidget(agentSelect_, 1);

    taskPromptEdit_ = new QLineEdit(taskGroup);
    taskPromptEdit_->setPlaceholderText(tr("Describe multi-step goal (e.g. Audit C++ codebase for security risks, run command, and write build report)"));
    taskLayout->addWidget(taskPromptEdit_, 3);

    auto* runBtn = new QPushButton(tr("Run Autonomous Agent"), taskGroup);
    runBtn->setObjectName("primaryBtn");
    connect(runBtn, &QPushButton::clicked, this, &AgentsWorkspace::runAgentTask);
    taskLayout->addWidget(runBtn, 1);

    mainLayout->addWidget(taskGroup);

    // Main Splitter: Step Progress Tree | Reasoning Trace | Persistent Memory Viewer
    auto* mainSplitter = new QSplitter(Qt::Horizontal, this);

    // Left Panel: Multi-Step Progress Tree
    auto* leftContainer = new QWidget(mainSplitter);
    auto* leftLayout = new QVBoxLayout(leftContainer);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    auto* stepsLabel = new QLabel(tr("Visible Multi-Step Progress:"), leftContainer);
    stepsLabel->setStyleSheet("font-weight: 600; color: #9ca3af;");
    leftLayout->addWidget(stepsLabel);

    taskStepsTree_ = new QTreeWidget(leftContainer);
    taskStepsTree_->setHeaderLabels({tr("Step #"), tr("Description"), tr("Status"), tr("Tool")});
    taskStepsTree_->setColumnWidth(0, 60);
    taskStepsTree_->setColumnWidth(1, 180);
    taskStepsTree_->setColumnWidth(2, 80);
    leftLayout->addWidget(taskStepsTree_, 1);

    mainSplitter->addWidget(leftContainer);

    // Middle Panel: Reasoning Trace & Output Stream
    auto* midContainer = new QWidget(mainSplitter);
    auto* midLayout = new QVBoxLayout(midContainer);
    midLayout->setContentsMargins(0, 0, 0, 0);

    auto* traceLabel = new QLabel(tr("Reasoning Trace & Transparency Stream:"), midContainer);
    traceLabel->setStyleSheet("font-weight: 600; color: #9ca3af;");
    midLayout->addWidget(traceLabel);

    reasoningTraceEdit_ = new QTextEdit(midContainer);
    reasoningTraceEdit_->setReadOnly(true);
    midLayout->addWidget(reasoningTraceEdit_, 1);

    mainSplitter->addWidget(midContainer);

    // Right Panel: Tools & Persistent Memory Viewer
    auto* rightContainer = new QWidget(mainSplitter);
    auto* rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    auto* memLabel = new QLabel(tr("Agent Persistent Memory Store (SQLite):"), rightContainer);
    memLabel->setStyleSheet("font-weight: 600; color: #9ca3af;");
    rightLayout->addWidget(memLabel);

    memoryTable_ = new QTableWidget(rightContainer);
    memoryTable_->setColumnCount(3);
    memoryTable_->setHorizontalHeaderLabels({tr("Agent ID"), tr("Memory Key"), tr("Value")});
    memoryTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    memoryTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    memoryTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    rightLayout->addWidget(memoryTable_, 1);

    auto* clearMemBtn = new QPushButton(tr("Clear Agent Memory"), rightContainer);
    connect(clearMemBtn, &QPushButton::clicked, this, &AgentsWorkspace::clearAgentMemory);
    rightLayout->addWidget(clearMemBtn);

    mainSplitter->addWidget(rightContainer);
    mainSplitter->setSizes({250, 350, 250});

    mainLayout->addWidget(mainSplitter, 1);

    statusLabel_ = new QLabel(tr("Agent Execution Engine Ready | Permission Model Active"), this);
    statusLabel_->setStyleSheet("font-size: 11px; color: #9ca3af; font-weight: 500;");
    mainLayout->addWidget(statusLabel_);
}

void AgentsWorkspace::refreshAgentsAndTools() {
    // Refresh tools
}

void AgentsWorkspace::refreshAgentMemories() {
    memoryTable_->setRowCount(0);
    if (!memoryStore_) return;

    const std::string agentId = agentSelect_->currentText().toStdString();
    const auto mems = memoryStore_->listMemories(agentId);

    for (const auto& m : mems) {
        int row = memoryTable_->rowCount();
        memoryTable_->insertRow(row);
        memoryTable_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(m.agentId)));
        memoryTable_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(m.key)));
        memoryTable_->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(m.value)));
    }
}

void AgentsWorkspace::runAgentTask() {
    const QString agentId = agentSelect_->currentText();
    const QString prompt = taskPromptEdit_->text().trimmed();

    if (prompt.isEmpty()) {
        QMessageBox::information(this, tr("Task Prompt Required"), tr("Please enter a multi-step task prompt for the agent."));
        return;
    }

    taskStepsTree_->clear();
    reasoningTraceEdit_->clear();

    const QString timeStr = QDateTime::currentDateTime().toString("hh:mm:ss");
    reasoningTraceEdit_->append(QString("[%1] DISPATCHING MULTI-STEP AGENT: %2").arg(timeStr).arg(agentId));
    reasoningTraceEdit_->append(QString("[%1] Goal: \"%2\"\n").arg(timeStr).arg(prompt));

    if (executor_) {
        auto task = executor_->executeTask(
            agentId.toStdString(), prompt.toStdString(), "",
            [this](const core::ai::AgentTaskStep& step, const std::string& currentReasoning) {
                auto* item = new QTreeWidgetItem(taskStepsTree_);
                item->setText(0, QString::number(step.stepNumber));
                item->setText(1, QString::fromStdString(step.description));
                item->setText(2, QString::fromStdString(step.status));
                item->setText(3, QString::fromStdString(step.toolName));

                reasoningTraceEdit_->append(QString::fromStdString(currentReasoning));
                if (!step.output.empty()) {
                    reasoningTraceEdit_->append(QString("Step Output:\n%1\n").arg(QString::fromStdString(step.output)));
                }
            });

        reasoningTraceEdit_->append(QString("Execution Completed with Status: %1").arg(QString::fromStdString(task.status)));
    }

    refreshAgentMemories();
    taskPromptEdit_->clear();
}

void AgentsWorkspace::executeSelectedTool() {}

void AgentsWorkspace::clearAgentMemory() {
    if (memoryStore_) {
        memoryStore_->clearAllMemories(agentSelect_->currentText().toStdString());
        refreshAgentMemories();
        QMessageBox::information(this, tr("Memory Cleared"), tr("Agent memory cleared from SQLite database store."));
    }
}

} // namespace nexus::ui::agents
