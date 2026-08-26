#include "nexus/ui/models/ModelsWorkspace.hpp"

#include "nexus/core/ai/AIEngine.hpp"

#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <cstdlib>

namespace nexus::ui::models {

ModelsWorkspace::ModelsWorkspace(std::shared_ptr<core::ai::AIEngine> aiEngine, QWidget* parent)
    : QWidget(parent), aiEngine_(std::move(aiEngine)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    // Title & Active Provider Header Card
    auto* headerGroup = new QGroupBox(tr("Active AI Provider Engine"), this);
    auto* headerLayout = new QHBoxLayout(headerGroup);

    headerLayout->addWidget(new QLabel(tr("Current Active Provider:"), headerGroup), 0);

    activeProviderCombo_ = new QComboBox(headerGroup);
    headerLayout->addWidget(activeProviderCombo_, 1);

    auto* refreshBtn = new QPushButton(tr("Refresh Models & Status"), headerGroup);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    headerLayout->addWidget(refreshBtn, 0);

    layout->addWidget(headerGroup);

    // Models & Providers Inventory Table
    auto* tableGroup = new QGroupBox(tr("Registered AI Model Providers Inventory"), this);
    auto* tableLayout = new QVBoxLayout(tableGroup);

    modelsTable_ = new QTableWidget(0, 4, tableGroup);
    modelsTable_->setHorizontalHeaderLabels({tr("Provider"), tr("Type / Mode"), tr("Supported Models"), tr("API Key / Config Status")});
    modelsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    modelsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    modelsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    tableLayout->addWidget(modelsTable_);
    layout->addWidget(tableGroup, 1);

    statusLabel_ = new QLabel(tr("Select an active provider to route all AI chat & code completion requests."), this);
    statusLabel_->setStyleSheet("color: #888888; font-style: italic;");
    layout->addWidget(statusLabel_);

    connect(refreshBtn, &QPushButton::clicked, this, &ModelsWorkspace::refreshModelList);
    connect(activeProviderCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ModelsWorkspace::onSetActiveProvider);

    refreshModelList();
}

void ModelsWorkspace::refreshModelList() {
    activeProviderCombo_->blockSignals(true);
    activeProviderCombo_->clear();
    modelsTable_->setRowCount(0);

    if (!aiEngine_) {
        activeProviderCombo_->addItem(tr("Mock Provider"));
        activeProviderCombo_->blockSignals(false);
        return;
    }

    const auto providers = aiEngine_->registeredProviders();
    const auto activeProv = aiEngine_->activeProvider();
    std::string activeName = activeProv ? activeProv->providerName() : "";

    int activeIdx = 0;
    int row = 0;

    for (const auto& name : providers) {
        activeProviderCombo_->addItem(QString::fromStdString(name));
        if (name == activeName) {
            activeIdx = row;
        }

        modelsTable_->insertRow(row);
        modelsTable_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(name)));

        QString typeStr = (name == "ollama") ? tr("Local LLM Server") :
                          (name == "mock") ? tr("Local Simulator") : tr("Cloud AI API");
        modelsTable_->setItem(row, 1, new QTableWidgetItem(typeStr));

        // Model list placeholder or query
        QString modelsStr = (name == "gemini") ? "gemini-1.5-flash, gemini-1.5-pro" :
                             (name == "deepseek") ? "deepseek-coder, deepseek-chat" :
                             (name == "groq") ? "llama-3.3-70b-versatile, mixtral-8x7b-32768" :
                             (name == "openai") ? "gpt-4o, gpt-4o-mini, gpt-3.5-turbo" :
                             (name == "ollama") ? "qwen2.5-coder:1.5b, llama3, mistral" : "mock-v1";
        modelsTable_->setItem(row, 2, new QTableWidgetItem(modelsStr));

        // Key Config Status
        bool hasKey = false;
        if (name == "gemini") hasKey = (std::getenv("GEMINI_API_KEY") != nullptr);
        else if (name == "deepseek") hasKey = (std::getenv("DEEPSEEK_API_KEY") != nullptr);
        else if (name == "groq") hasKey = (std::getenv("GROQ_API_KEY") != nullptr);
        else if (name == "openai") hasKey = (std::getenv("OPENAI_API_KEY") != nullptr);
        else if (name == "ollama" || name == "mock") hasKey = true;

        QTableWidgetItem* keyItem = new QTableWidgetItem(hasKey ? tr("✅ Configured / Ready") : tr("⚠️ Key Missing (Set in Settings)"));
        keyItem->setForeground(hasKey ? Qt::green : Qt::yellow);
        modelsTable_->setItem(row, 3, keyItem);

        row++;
    }

    if (activeProviderCombo_->count() > 0) {
        activeProviderCombo_->setCurrentIndex(activeIdx);
    }
    activeProviderCombo_->blockSignals(false);
}

void ModelsWorkspace::onSetActiveProvider(int index) {
    if (index < 0 || !aiEngine_) return;
    const std::string name = activeProviderCombo_->itemText(index).toStdString();
    aiEngine_->setActiveProvider(name);
    statusLabel_->setText(tr("Active AI provider switched to: %1").arg(QString::fromStdString(name)));
}

} // namespace nexus::ui::models
