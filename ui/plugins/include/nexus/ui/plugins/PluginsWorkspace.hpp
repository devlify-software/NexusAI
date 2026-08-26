#pragma once

#include <QWidget>

#include <memory>

namespace nexus::core::plugins {
class PluginManager;
}

QT_BEGIN_NAMESPACE
class QLineEdit;
class QTableWidget;
class QLabel;
class QPushButton;
class QComboBox;
QT_END_NAMESPACE

namespace nexus::ui::plugins {

/// The Plugins workspace allows browsing installed AI plugins and extensions,
/// toggling plugin state, loading external plugin modules, and inspecting capabilities.
class PluginsWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit PluginsWorkspace(std::shared_ptr<core::plugins::PluginManager> pluginManager = nullptr,
                             QWidget* parent = nullptr);
    ~PluginsWorkspace() override = default;

private:
    void buildUi();
    void refreshPluginList();
    void filterPlugins(const QString& query);
    void loadExternalPlugin();
    void toggleSelectedPlugin();

    std::shared_ptr<core::plugins::PluginManager> pluginManager_;

    QLineEdit* searchEdit_ = nullptr;
    QComboBox* typeFilter_ = nullptr;
    QTableWidget* pluginTable_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* loadBtn_ = nullptr;
    QPushButton* toggleBtn_ = nullptr;
};

} // namespace nexus::ui::plugins
