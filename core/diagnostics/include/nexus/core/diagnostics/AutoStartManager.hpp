#pragma once

namespace nexus::core::diagnostics {

/// Manages native operating system startup / login auto-launch registration
/// across Windows (Registry), macOS (LaunchAgent plist), and Linux (XDG Autostart .desktop file).
class AutoStartManager final {
public:
    [[nodiscard]] static bool isAutoStartEnabled();
    static bool setAutoStartEnabled(bool enabled);
};

} // namespace nexus::core::diagnostics
