#pragma once

#include <QWidget>

#include <memory>

#include "nexus/core/commands/CommandRegistry.hpp"

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::ui::devtools {

/// The "Developer Tools" workspace. Tabs:
///  - Logs (reuses ui::shell::LogsPanel — same live log tail as the
///    Logs dock panel, not a separate implementation)
///  - Configuration (read-only live config viewer)
///  - Debug Console (search + run any real registered command)
///  - Performance (real process memory/thread/CPU-time on Linux; honest
///    "not available" elsewhere — see ProcessMetrics)
///  - Event Monitor / Plugin Monitor: explicitly deferred placeholders,
///    since neither the event bus nor the plugin system exist yet
///    (both are still just scaffolded directories) — building a monitor
///    for infrastructure that doesn't exist would just be decoration.
class DevToolsWorkspace final : public QWidget {
    Q_OBJECT

public:
    DevToolsWorkspace(std::shared_ptr<core::config::ConfigurationManager> config,
                      std::shared_ptr<core::commands::CommandRegistry> commands,
                      QWidget* parent = nullptr);
};

} // namespace nexus::ui::devtools
