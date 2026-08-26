#pragma once

#include <QFrame>
#include <QString>

QT_BEGIN_NAMESPACE
class QLabel;
class QHBoxLayout;
class QWidget;
QT_END_NAMESPACE

namespace nexus::ui::widgets {

/// A standardized Vercel/Linear-style Page Header widget used across all NexusAI workspaces.
/// Provides title, subtitle, optional status badge, and a right-aligned action area.
class PageHeaderWidget final : public QFrame {
    Q_OBJECT

public:
    explicit PageHeaderWidget(const QString& title,
                             const QString& subtitle = QString(),
                             QWidget* parent = nullptr);

    void setTitle(const QString& title);
    void setSubtitle(const QString& subtitle);

    /// Adds an action widget (e.g. QPushButton, QComboBox, QLineEdit) to the right-aligned header toolbar.
    void addActionWidget(QWidget* widget);

private:
    QLabel* titleLabel_ = nullptr;
    QLabel* subtitleLabel_ = nullptr;
    QHBoxLayout* actionsLayout_ = nullptr;
};

} // namespace nexus::ui::widgets
