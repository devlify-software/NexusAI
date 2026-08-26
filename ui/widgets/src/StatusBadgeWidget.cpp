#include "nexus/ui/widgets/StatusBadgeWidget.hpp"

namespace nexus::ui::widgets {

StatusBadgeWidget::StatusBadgeWidget(BadgeState state, const QString& text, QWidget* parent)
    : QLabel(parent) {
    setBadgeState(state, text);
}

StatusBadgeWidget::StatusBadgeWidget(const QString& text, QWidget* parent)
    : QLabel(text, parent) {
    setBadgeState(BadgeState::Info, text);
}

void StatusBadgeWidget::setBadgeState(BadgeState state, const QString& text) {
    setText(text);
    setContentsMargins(8, 2, 8, 2);

    QString bg, border, color;
    switch (state) {
        case BadgeState::Active:
        case BadgeState::Online:
            bg = "rgba(16, 185, 129, 0.15)";
            border = "rgba(16, 185, 129, 0.4)";
            color = "#10B981";
            break;
        case BadgeState::Syncing:
        case BadgeState::Warning:
            bg = "rgba(245, 158, 11, 0.15)";
            border = "rgba(245, 158, 11, 0.4)";
            color = "#F59E0B";
            break;
        case BadgeState::Offline:
        case BadgeState::Error:
            bg = "rgba(239, 68, 68, 0.15)";
            border = "rgba(239, 68, 68, 0.4)";
            color = "#EF4444";
            break;
        case BadgeState::Info:
        default:
            bg = "rgba(0, 240, 255, 0.15)";
            border = "rgba(0, 240, 255, 0.4)";
            color = "#00F0FF";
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
    ).arg(bg, border, color));
}

} // namespace nexus::ui::widgets
