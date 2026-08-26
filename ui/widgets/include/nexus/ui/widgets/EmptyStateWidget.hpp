#pragma once

#include <QFrame>

#include <functional>

QT_BEGIN_NAMESPACE
class QLabel;
class QPushButton;
QT_END_NAMESPACE

namespace nexus::ui::widgets {

/// A reusable "nothing here yet" card: title, message, and an optional
/// action button. Replaces the ad-hoc empty-state frames that used to be
/// built inline wherever needed (e.g. the Dashboard's Recent
/// Conversations/Files/Projects cards).
class EmptyStateWidget final : public QFrame {
    Q_OBJECT

public:
    EmptyStateWidget(const QString& title, const QString& message, QWidget* parent = nullptr);

    /// Adds (or replaces) an action button below the message.
    void setAction(const QString& label, std::function<void()> callback);

private:
    QLabel* titleLabel_ = nullptr;
    QLabel* messageLabel_ = nullptr;
    QPushButton* actionButton_ = nullptr;
};

} // namespace nexus::ui::widgets
