#pragma once

#include "nexus/core/theme/DesignTokens.hpp"

#include <QLabel>
#include <QString>

namespace nexus::ui::widgets {

enum class BadgeState {
    Active,    // success
    Online,    // success
    Syncing,   // warning
    Warning,   // warning
    Offline,   // error
    Error,     // error
    Info       // accent
};

/// Reusable status badge pill component used across all list/table/card views in NexusAI.
///
/// Colors are read from the active theme's ColorTokens rather than
/// hardcoded literals, so this badge honors HighContrast's deliberate
/// choice of blue/yellow/orange over green/red for success/warning/error —
/// a badge that hardcoded pure red/green would silently defeat that
/// choice for colorblind users every time it appeared. Each state also
/// gets a distinct leading glyph (not just a color) so state is legible
/// without color at all.
class StatusBadgeWidget final : public QLabel {
    Q_OBJECT

public:
    explicit StatusBadgeWidget(BadgeState state, const QString& text,
                                const core::theme::ColorTokens& colors,
                                QWidget* parent = nullptr);
    explicit StatusBadgeWidget(const QString& text, const core::theme::ColorTokens& colors,
                                QWidget* parent = nullptr);

    void setBadgeState(BadgeState state, const QString& text);
    /// Call after a theme change to re-resolve colors without recreating the badge.
    void setColors(const core::theme::ColorTokens& colors);

private:
    void applyStyle();

    core::theme::ColorTokens colors_;
    BadgeState state_ = BadgeState::Info;
    QString text_;
};

} // namespace nexus::ui::widgets
