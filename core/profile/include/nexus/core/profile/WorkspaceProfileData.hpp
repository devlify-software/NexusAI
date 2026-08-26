#pragma once

#include <string>

namespace nexus::core::profile {

/// A named bundle of the settings this app already lets a user configure
/// individually (theme, font scale, locale, panel layout) — a "workspace
/// profile" is just a snapshot of those four things under one name, not a
/// new settings system of its own. `layoutName` references a layout
/// already saved via PanelManager (this struct only stores its name, not
/// the layout data itself — PanelManager remains the one place layout
/// bytes live).
struct WorkspaceProfileData {
    std::string name;
    std::string layoutName;
    std::string themeMode;   // matches core::theme::themeModeToString()
    double fontScale = 1.0;
    std::string locale;      // matches core::i18n::LocalizationManager locale codes
};

} // namespace nexus::core::profile
