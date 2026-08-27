#pragma once

#include <string>

namespace nexus::core::theme {

/// Which palette is active. Auto resolves to Light or Dark based on the
/// platform's reported color scheme at ThemeManager::applyTheme() time.
/// HighContrast is never auto-resolved into — it's only ever entered by
/// explicit user choice.
enum class ThemeMode { Light, Dark, Auto, HighContrast };

[[nodiscard]] inline std::string themeModeToString(ThemeMode mode) {
    switch (mode) {
        case ThemeMode::Light:        return "light";
        case ThemeMode::Dark:         return "dark";
        case ThemeMode::Auto:         return "auto";
        case ThemeMode::HighContrast: return "high-contrast";
    }
    return "dark";
}

[[nodiscard]] inline ThemeMode themeModeFromString(const std::string& value) {
    if (value == "light") return ThemeMode::Light;
    if (value == "auto") return ThemeMode::Auto;
    if (value == "high-contrast") return ThemeMode::HighContrast;
    return ThemeMode::Dark;
}

/// Flat color palette for a single resolved theme (Light or Dark — Auto is
/// resolved to one of these before use). Hex strings so they can be dropped
/// directly into Qt stylesheets without conversion.
struct ColorTokens {
    std::string background;
    std::string surface;
    std::string surfaceElevated;
    std::string border;
    std::string textPrimary;
    std::string textSecondary;
    std::string accent;
    std::string accentHover;
    std::string success;
    std::string warning;
    std::string error;
    /// Text/foreground color to use on top of a solid `accent`-colored
    /// surface (selected sidebar item, primary button, selected tab).
    /// Previously this was hardcoded to `#040914` directly in the
    /// stylesheet, which only happened to work because every existing
    /// theme's accent is light/bright enough for dark text — a future
    /// theme with a darker accent would silently produce unreadable
    /// dark-on-dark text. Each theme now states its own correct contrast
    /// choice explicitly.
    std::string textOnAccent;
};

/// Spacing/radius scale shared by all themes (a design system keeps these
/// constant across themes so switching theme never reflows layout).
/// fontScale is the one exception — it's a user accessibility preference,
/// not part of a theme's visual identity, and applies on top of whichever
/// theme is active.
struct MetricTokens {
    int spacingXs = 4;
    int spacingSm = 8;
    int spacingMd = 16;
    int spacingLg = 24;
    int spacingXl = 32;
    int radiusSm = 4;
    int radiusMd = 8;
    int radiusLg = 12;
    double fontScale = 1.0;
};

[[nodiscard]] inline ColorTokens darkColorTokens() {
    return ColorTokens{
        .background = "#040914",
        .surface = "#071325",
        .surfaceElevated = "#0E1E36",
        .border = "#1B3B60",
        .textPrimary = "#E0F7FC",
        .textSecondary = "#7DD3FC",
        .accent = "#00F0FF",
        .accentHover = "#38BDF8",
        .success = "#10B981",
        .warning = "#F59E0B",
        .error = "#EF4444",
        .textOnAccent = "#040914", // dark navy reads fine on the bright cyan accent
    };
}

[[nodiscard]] inline ColorTokens lightColorTokens() {
    return ColorTokens{
        .background = "#f5f6f8",
        .surface = "#ffffff",
        .surfaceElevated = "#ffffff",
        .border = "#dcdfe4",
        .textPrimary = "#1c1e21",
        .textSecondary = "#5c6066",
        .accent = "#3468d4",
        .accentHover = "#255bcf",
        .success = "#2e8b52",
        .warning = "#b9791f",
        .error = "#c23b31",
        // Measured contrast against this theme's accent (#3468d4):
        // white ≈5.15:1 (passes AA), dark navy ≈3.96:1 (fails AA for
        // normal text) — white is the correct choice here, not the dark
        // text that happens to work on the other two themes.
        .textOnAccent = "#ffffff",
    };
}

/// Maximum-contrast palette: pure black/white with a bright yellow accent
/// (WCAG-AAA-friendly against both). Success/warning/error lean on blue
/// and yellow tones rather than the traditional green/red pair, so the
/// distinction doesn't rely solely on a channel many colorblind users
/// can't reliably separate. This reduces color-only reliance; it doesn't
/// eliminate it — none of these are yet paired with a non-color cue like
/// an icon or pattern, which would be the complete fix.
[[nodiscard]] inline ColorTokens highContrastColorTokens() {
    return ColorTokens{
        .background = "#000000",
        .surface = "#0a0a0a",
        .surfaceElevated = "#141414",
        .border = "#ffffff",
        .textPrimary = "#ffffff",
        .textSecondary = "#e0e0e0",
        .accent = "#ffd60a",
        .accentHover = "#ffe452",
        .success = "#4ea8ff",  // blue rather than green
        .warning = "#ffd60a",  // bright yellow
        .error = "#ff6b35",    // orange rather than pure red
        .textOnAccent = "#000000", // max contrast against the bright yellow accent
    };
}

[[nodiscard]] inline MetricTokens defaultMetricTokens() { return MetricTokens{}; }

} // namespace nexus::core::theme
