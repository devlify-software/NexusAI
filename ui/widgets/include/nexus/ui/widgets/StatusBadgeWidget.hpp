#pragma once

#include <QLabel>
#include <QString>

namespace nexus::ui::widgets {

enum class BadgeState {
    Active,    // Green
    Online,    // Green
    Syncing,   // Amber / Yellow
    Warning,   // Amber
    Offline,   // Red
    Error,     // Red
    Info       // Cyan
};

/// Reusable status badge pill component used across all list/table/card views in NexusAI.
class StatusBadgeWidget final : public QLabel {
    Q_OBJECT

public:
    explicit StatusBadgeWidget(BadgeState state, const QString& text, QWidget* parent = nullptr);
    explicit StatusBadgeWidget(const QString& text, QWidget* parent = nullptr);

    void setBadgeState(BadgeState state, const QString& text);
};

} // namespace nexus::ui::widgets
