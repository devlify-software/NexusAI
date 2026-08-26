#pragma once

#include <QFrame>

QT_BEGIN_NAMESPACE
class QLabel;
QT_END_NAMESPACE

namespace nexus::ui::shell {

/// A small labeled-value card (e.g. "Theme: Dark"). The first reusable
/// widget toward a shared component library — deliberately minimal: title
/// + value + optional subtitle, styled via the "infoCard" object name so
/// ThemeManager::buildStylesheet() can target it.
class InfoCard final : public QFrame {
    Q_OBJECT

public:
    explicit InfoCard(const QString& title, QWidget* parent = nullptr);

    void setValue(const QString& value);
    void setSubtitle(const QString& subtitle);

private:
    QLabel* valueLabel_ = nullptr;
    QLabel* subtitleLabel_ = nullptr;
};

} // namespace nexus::ui::shell
