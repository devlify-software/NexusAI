#pragma once

#include <QObject>
#include <QString>

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class QMainWindow;
class QDockWidget;
class QWidget;

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::ui::docking {

/// Describes a dockable panel before it's ever shown. `factory` is called
/// exactly once, the first time the panel is shown; the resulting widget
/// is then owned by the QDockWidget for the panel's lifetime.
struct PanelDescriptor {
    std::string id;
    QString title;
    Qt::DockWidgetArea defaultArea = Qt::BottomDockWidgetArea;
    std::function<QWidget*()> factory;
};

/// Manages dockable panels on top of Qt's own QDockWidget system — this
/// class does not reimplement docking geometry/hit-testing, it wraps
/// QMainWindow's dock API with panel identity, lazy construction, and
/// named "layout profile" persistence (save/load/export/import), which is
/// what QMainWindow doesn't provide out of the box.
///
/// Layout profiles are stored as base64-encoded QMainWindow::saveState()
/// blobs under "layouts.<name>" in the same JSON config file as everything
/// else. Profile names must not contain '.' (reserved as the config key
/// separator).
class PanelManager final : public QObject {
    Q_OBJECT

public:
    PanelManager(QMainWindow& host, std::shared_ptr<core::config::ConfigurationManager> config,
                QObject* parent = nullptr);

    /// @throws std::invalid_argument if a panel with this id is already
    ///         registered, or if factory is unset.
    void registerPanel(PanelDescriptor descriptor);

    /// Creates (on first call) and shows the panel, docked at its
    /// defaultArea unless it's already been moved/floated by the user.
    /// @throws std::out_of_range if id isn't registered.
    void showPanel(const std::string& id);
    void hidePanel(const std::string& id);
    void togglePanel(const std::string& id);
    [[nodiscard]] bool isPanelOpen(const std::string& id) const;
    [[nodiscard]] std::vector<std::string> registeredPanelIds() const;

    void floatPanel(const std::string& id);
    void dockPanel(const std::string& id, Qt::DockWidgetArea area);

    /// Docks `secondId`'s panel as a tab alongside `firstId`'s. Both must
    /// already be shown.
    void tabifyPanels(const std::string& firstId, const std::string& secondId);

    /// Persists the host window's current dock/toolbar layout as a named
    /// profile ("workspace template").
    void saveLayout(const std::string& name);

    /// Restores a previously saved layout. Returns false if `name` was
    /// never saved.
    bool loadLayout(const std::string& name);

    [[nodiscard]] std::vector<std::string> listLayouts() const;
    void deleteLayout(const std::string& name);

    /// Writes a named layout to a standalone JSON file for sharing between
    /// installs.
    /// @throws std::out_of_range if `name` was never saved.
    /// @throws std::runtime_error if the file cannot be written.
    void exportLayout(const std::string& name, const std::filesystem::path& filePath) const;

    /// Reads a layout previously written by exportLayout() and stores it
    /// under `name`, ready for loadLayout(name).
    /// @throws std::runtime_error if the file is missing or malformed.
    void importLayout(const std::filesystem::path& filePath, const std::string& name);

signals:
    void panelVisibilityChanged(QString id, bool visible);

private:
    struct PanelInstance {
        PanelDescriptor descriptor;
        QDockWidget* dockWidget = nullptr; // null until first shown
    };

    [[nodiscard]] PanelInstance& requirePanel(const std::string& id);
    [[nodiscard]] QDockWidget& ensureDockWidget(PanelInstance& instance);

    QMainWindow& host_;
    std::shared_ptr<core::config::ConfigurationManager> config_;
    std::unordered_map<std::string, PanelInstance> panels_;
};

} // namespace nexus::ui::docking
