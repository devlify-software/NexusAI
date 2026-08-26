#pragma once

#include <QWidget>
#include <memory>

namespace nexus::core::ai {
class AIEngine;
}

QT_BEGIN_NAMESPACE
class QTableWidget;
class QLabel;
class QPushButton;
class QComboBox;
QT_END_NAMESPACE

namespace nexus::ui::models {

/// Workspace showing available AI models & providers, API health status,
/// active model selector, and provider metrics.
class ModelsWorkspace final : public QWidget {
    Q_OBJECT

public:
    explicit ModelsWorkspace(std::shared_ptr<core::ai::AIEngine> aiEngine, QWidget* parent = nullptr);

private slots:
    void refreshModelList();
    void onSetActiveProvider(int index);

private:
    std::shared_ptr<core::ai::AIEngine> aiEngine_;

    QComboBox* activeProviderCombo_ = nullptr;
    QTableWidget* modelsTable_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace nexus::ui::models
