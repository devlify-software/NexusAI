#pragma once

#include <QWidget>
#include <memory>

#include "nexus/core/ai/AgentExecutor.hpp"
#include "nexus/core/ai/AgentToolEngine.hpp"

namespace nexus::core::ai {
class AIEngine;
class AgentMemoryStore;
}

QT_BEGIN_NAMESPACE
class QLineEdit;
class QTableWidget;
class QLabel;
class QPushButton;
class QTextEdit;
class QComboBox;
class QTreeWidget;
QT_END_NAMESPACE

namespace nexus::ui::agents {

/// AgentsWorkspace allows orchestrating autonomous multi-step AI agents, inspecting
/// reasoning trace logs, checking tool permissions, and managing persistent memory.
class AgentsWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit AgentsWorkspace(std::shared_ptr<core::ai::AIEngine> aiEngine = nullptr,
                             std::shared_ptr<core::ai::AgentMemoryStore> memoryStore = nullptr,
                             QWidget* parent = nullptr);
    ~AgentsWorkspace() override = default;

private:
    void buildUi();
    void refreshAgentsAndTools();
    void refreshAgentMemories();
    void executeSelectedTool();
    void runAgentTask();
    void clearAgentMemory();

    std::shared_ptr<core::ai::AIEngine> aiEngine_;
    std::shared_ptr<core::ai::AgentMemoryStore> memoryStore_;
    std::shared_ptr<core::ai::AgentToolEngine> toolEngine_;
    std::unique_ptr<core::ai::AgentExecutor> executor_;

    QComboBox* agentSelect_ = nullptr;
    QLineEdit* taskPromptEdit_ = nullptr;
    QTableWidget* toolsTable_ = nullptr;
    QTreeWidget* taskStepsTree_ = nullptr;
    QTextEdit* reasoningTraceEdit_ = nullptr;
    QTableWidget* memoryTable_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace nexus::ui::agents
