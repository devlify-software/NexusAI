#pragma once

#include <QWidget>
#include <memory>

#include "nexus/core/commands/CommandRegistry.hpp"

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::core::events {
class EventBus;
}

namespace nexus::core::plugins {
class PluginManager;
}

namespace nexus::ui::devtools {

/// The "Developer Tools" workspace. Tabs:
///  - Logs
///  - Configuration
///  - Debug Console
///  - Performance
///  - Event Monitor
///  - Plugin Monitor
class DevToolsWorkspace final : public QWidget {
    Q_OBJECT

public:
    DevToolsWorkspace(std::shared_ptr<core::config::ConfigurationManager> config,
                      std::shared_ptr<core::commands::CommandRegistry> commands,
                      std::shared_ptr<core::events::EventBus> eventBus = nullptr,
                      std::shared_ptr<core::plugins::PluginManager> pluginManager = nullptr,
                      QWidget* parent = nullptr);
};

} // namespace nexus::ui::devtools
