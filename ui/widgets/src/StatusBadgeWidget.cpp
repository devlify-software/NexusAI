#include "nexus/ui/widgets/StatusBadgeWidget.hpp"

#include <QColor>

namespace nexus::ui::widgets {

namespace {
// A leading glyph per state, distinct enough to read without relying on
// color — filled vs. hollow vs. triangular shapes, not just three dots
// in different colors.
QString glyphFor(BadgeState state) {
    switch (state) {
        case BadgeState::Active:
        case BadgeState::Online:
            return QStringLiteral("\u25CF"); // ●
        case BadgeState::Syncing:
        case BadgeState::Warning:
            return QStringLiteral("\u25B2"); // ▲
        case BadgeState::Offline:
        case BadgeState::Error:
            return QStringLiteral("\u2715"); // ✕
        case BadgeState::Info:
        default:
            return QStringLiteral("\u25CB"); // ○
    }
}

QString rgba(const std::string& hex, double alpha) {
    const QColor c(QString::fromStdString(hex));
    return QString("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha);
}
} // namespace

StatusBadgeWidget::StatusBadgeWidget(BadgeState state, const QString& text,
                                      const core::theme::ColorTokens& colors, QWidget* parent)
    : QLabel(parent), colors_(colors) {
    setBadgeState(state, text);
}

StatusBadgeWidget::StatusBadgeWidget(const QString& text, const core::theme::ColorTokens& colors,
                                      QWidget* parent)
    : QLabel(parent), colors_(colors) {
    setBadgeState(BadgeState::Info, text);
}

void StatusBadgeWidget::setBadgeState(BadgeState state, const QString& text) {
    state_ = state;
    text_ = text;
    applyStyle();
}

void StatusBadgeWidget::setColors(const core::theme::ColorTokens& colors) {
    colors_ = colors;
    applyStyle();
}

void StatusBadgeWidget::applyStyle() {
    setText(QString("%1 %2").arg(glyphFor(state_), text_));
    setContentsMargins(8, 2, 8, 2);

    std::string tone;
    switch (state_) {
        case BadgeState::Active:
        case BadgeState::Online:
            tone = colors_.success;
            break;
        case BadgeState::Syncing:
        case BadgeState::Warning:
            tone = colors_.warning;
            break;
        case BadgeState::Offline:
        case BadgeState::Error:
            tone = colors_.error;
            break;
        case BadgeState::Info:
        default:
            tone = colors_.accent;
            break;
    }

    setStyleSheet(QString(
        "StatusBadgeWidget { "
        "background-color: %1; "
        "border: 1px solid %2; "
        "color: %3; "
        "border-radius: 10px; "
        "font-size: 11px; "
        "font-weight: 600; "
        "font-family: 'Inter', 'Segoe UI', sans-serif; "
        "padding: 2px 8px; "
        "}"
    ).arg(rgba(tone, 0.15), rgba(tone, 0.4), QString::fromStdString(tone)));
}

} // namespace nexus::ui::widgets
