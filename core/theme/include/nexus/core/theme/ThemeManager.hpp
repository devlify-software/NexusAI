#pragma once

#include <QObject>
#include <QString>

#include <memory>

#include "nexus/core/theme/DesignTokens.hpp"

namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::core::theme {

/// Owns the application's active theme: resolves ThemeMode::Auto, builds the
/// Qt stylesheet for the resolved palette, applies it to QApplication, and
/// persists the user's choice via ConfigurationManager under "ui.theme".
///
/// A QObject (not copyable/movable) so it can emit themeChanged() to any
/// number of widgets without them polling.
class ThemeManager final : public QObject {
    Q_OBJECT

public:
    explicit ThemeManager(std::shared_ptr<core::config::ConfigurationManager> config,
                          QObject* parent = nullptr);

    /// Applies `mode` to the running QApplication and persists it (if
    /// `persist` is true — false is used internally during construction so
    /// startup doesn't rewrite a config value it just read).
    void applyTheme(ThemeMode mode, bool persist = true);

    [[nodiscard]] ThemeMode mode() const noexcept { return mode_; }

    /// The mode Auto currently resolves to, and the mode actually in effect
    /// (identical to mode() unless mode() == Auto).
    [[nodiscard]] ThemeMode resolvedMode() const noexcept { return resolvedMode_; }

    [[nodiscard]] const ColorTokens& colors() const noexcept { return colors_; }
    [[nodiscard]] const MetricTokens& metrics() const noexcept { return metrics_; }

    /// Sets the font scale (clamped to [0.8, 1.6]), persists it under
    /// "ui.fontScale", and emits fontScaleChanged(). This only updates the
    /// stored value and MetricTokens — actually applying it to the running
    /// application's font is the Widgets layer's job (this class has no
    /// Widgets dependency), typically in response to fontScaleChanged().
    void setFontScale(double scale);
    [[nodiscard]] double fontScale() const noexcept { return metrics_.fontScale; }

    /// Builds the full application stylesheet for `resolved` (Light or
    /// Dark only — callers resolve Auto before calling this).
    [[nodiscard]] static QString buildStylesheet(const ColorTokens& colors,
                                                 const MetricTokens& metrics);

signals:
    void themeChanged(nexus::core::theme::ThemeMode resolvedMode);
    void fontScaleChanged(double scale);

private:
    [[nodiscard]] static ThemeMode resolveAuto(ThemeMode mode);

    std::shared_ptr<core::config::ConfigurationManager> config_;
    ThemeMode mode_ = ThemeMode::Dark;
    ThemeMode resolvedMode_ = ThemeMode::Dark;
    ColorTokens colors_;
    MetricTokens metrics_;
};

} // namespace nexus::core::theme
