#include "nexus/ui/models/ModelsWorkspace.hpp"

#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QFrame>
#include <cstdlib>

namespace nexus::ui::models {

ModelsWorkspace::ModelsWorkspace(std::shared_ptr<core::ai::AIEngine> aiEngine, QWidget* parent)
    : QWidget(parent), aiEngine_(std::move(aiEngine)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("AI Models & Inference Routing Inventory"),
        tr("Manage local LLM connections, cloud AI API providers, key credentials, and active request routing."),
        this);
    layout->addWidget(headerWidget);

    // Active Provider Bar
    auto* providerBarLayout = new QHBoxLayout();
    providerBarLayout->setSpacing(10);

    auto* provLabel = new QLabel(tr("Current Active Provider:"), this);
    provLabel->setStyleSheet("font-weight: 600; color: #9ca3af;");
    providerBarLayout->addWidget(provLabel, 0);

    activeProviderCombo_ = new QComboBox(this);
    providerBarLayout->addWidget(activeProviderCombo_, 1);

    auto* refreshBtn = new QPushButton(tr("Refresh Models & Status"), this);
    refreshBtn->setObjectName("primaryBtn");
    refreshBtn->setCursor(Qt::PointingHandCursor);
    providerBarLayout->addWidget(refreshBtn, 0);

    layout->addLayout(providerBarLayout);

    // Models & Providers Inventory Table
    modelsTable_ = new QTableWidget(0, 4, this);
    modelsTable_->setHorizontalHeaderLabels({tr("Provider"), tr("Type / Mode"), tr("Supported Models"), tr("API Key / Config Status")});
    modelsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    modelsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    modelsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    modelsTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    modelsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    modelsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addWidget(modelsTable_, 1);

    statusLabel_ = new QLabel(tr("Select an active provider to route all AI chat & code completion requests."), this);
    statusLabel_->setStyleSheet("font-size: 11px; color: #9ca3af; font-weight: 500;");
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

        QTableWidgetItem* keyItem = new QTableWidgetItem(hasKey ? tr("● Configured / Ready") : tr("⚠️ Key Missing"));
        keyItem->setForeground(hasKey ? QBrush(QColor("#10b981")) : QBrush(QColor("#f59e0b")));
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
