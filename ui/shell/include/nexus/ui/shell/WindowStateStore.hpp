#pragma once

#include <memory>

class QMainWindow;

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::ui::shell {

/// Saves and restores a QMainWindow's geometry and dock/toolbar state
/// (QMainWindow::saveState()) through ConfigurationManager, so window size,
/// position, and panel layout survive an application restart.
///
/// Stored as base64 under "window.geometry" / "window.state" so it lives
/// in the same JSON config file as everything else, rather than a second
/// platform-specific store (e.g. QSettings).
class WindowStateStore final {
public:
    explicit WindowStateStore(std::shared_ptr<core::config::ConfigurationManager> config);

    /// Applies any previously saved geometry/state to `window`. Safe to call
    /// even if nothing was ever saved (no-op in that case).
    void restore(QMainWindow& window) const;

    /// Reads `window`'s current geometry/state and persists it.
    void save(const QMainWindow& window) const;

private:
    std::shared_ptr<core::config::ConfigurationManager> config_;
};

} // namespace nexus::ui::shell
