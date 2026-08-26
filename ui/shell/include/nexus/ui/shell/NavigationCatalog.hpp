#pragma once

#include <string>
#include <vector>

namespace nexus::ui::shell {

/// A single sidebar navigation destination. `id` is stable and used for
/// command palette "Open <label>" commands and state persistence; `label`
/// is what's shown in the sidebar.
struct SidebarItem {
    std::string id;
    std::string label;
};

/// The Phase 1/2A navigation set. Each destination currently resolves to a
/// placeholder central-area view (see MainWindow) until its owning
/// workspace is implemented in a later phase.
[[nodiscard]] inline std::vector<SidebarItem> defaultSidebarItems() {
    return {
        {"dashboard", "Dashboard"},
        {"ai-chat", "AI Chat"},
        {"agents", "Agents"},
        {"memory", "Memory"},
        {"knowledge-base", "Knowledge Base"},
        {"documents", "Documents"},
        {"automation", "Automation"},
        {"vision", "Computer Vision"},
        {"voice", "Voice"},
        {"plugins", "Plugins"},
        {"extensions", "Extensions"},
        {"settings", "Settings"},
        {"logs", "Logs"},
        {"developer-tools", "Developer Tools"},
        {"terminal", "Terminal"},
        {"models", "Models"},
        {"workspace", "Workspace"},
        {"history", "History"},
        {"security", "Security"},
        {"help", "Help"},
    };
}

} // namespace nexus::ui::shell
