#pragma once

#include <QStyle>

#include <string>
#include <vector>

namespace nexus::ui::shell {

/// A single sidebar navigation destination. `id` is stable and used for
/// command palette "Open <label>" commands and state persistence; `label`
/// is what's shown in the sidebar. `icon` is one of Qt's built-in
/// QStyle::StandardPixmap glyphs — deliberately not a bundled icon font
/// or SVG set, since the project ships exactly one image asset today
/// (the app icon) and standard-pixmap icons render correctly on every
/// platform with zero new resource files. With ~20 text-only destinations
/// stacked in one list, a scannable glyph per row is the highest-leverage
/// sidebar change available without adding an icon asset pipeline.
struct SidebarItem {
    std::string id;
    std::string label;
    QStyle::StandardPixmap icon;
};

/// The Phase 1/2A navigation set. Each destination currently resolves to a
/// placeholder central-area view (see MainWindow) until its owning
/// workspace is implemented in a later phase.
[[nodiscard]] inline std::vector<SidebarItem> defaultSidebarItems() {
    return {
        {"dashboard", "Dashboard", QStyle::SP_DesktopIcon},
        {"ai-chat", "AI Chat", QStyle::SP_MessageBoxInformation},
        {"agents", "Agents", QStyle::SP_ComputerIcon},
        {"memory", "Memory", QStyle::SP_DriveHDIcon},
        {"knowledge-base", "Knowledge Base", QStyle::SP_FileDialogDetailedView},
        {"documents", "Documents", QStyle::SP_FileIcon},
        {"automation", "Automation", QStyle::SP_BrowserReload},
        {"vision", "Computer Vision", QStyle::SP_FileDialogContentsView},
        {"voice", "Voice", QStyle::SP_MediaVolume},
        {"plugins", "Plugins", QStyle::SP_DriveNetIcon},
        {"extensions", "Extensions", QStyle::SP_FileDialogNewFolder},
        {"settings", "Settings", QStyle::SP_FileDialogDetailedView},
        {"logs", "Logs", QStyle::SP_FileDialogListView},
        {"developer-tools", "Developer Tools", QStyle::SP_ComputerIcon},
        {"terminal", "Terminal", QStyle::SP_CommandLink},
        {"models", "Models", QStyle::SP_DriveHDIcon},
        {"workspace", "Workspace", QStyle::SP_DirIcon},
        {"history", "History", QStyle::SP_ArrowBack},
        {"security", "Security", QStyle::SP_VistaShield},
        {"help", "Help", QStyle::SP_MessageBoxQuestion},
    };
}

} // namespace nexus::ui::shell
