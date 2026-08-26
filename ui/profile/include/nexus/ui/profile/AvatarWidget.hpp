#pragma once

#include <QWidget>

namespace nexus::ui::profile {

/// A circular avatar: shows the image at `avatarPath` if it loads
/// successfully, otherwise falls back to initials (derived from
/// `displayName`) drawn on a colored circle — the color is deterministic
/// per name (a hash of the name selects a hue), not random, so the same
/// person's fallback avatar looks the same across sessions.
class AvatarWidget final : public QWidget {
    Q_OBJECT

public:
    explicit AvatarWidget(QWidget* parent = nullptr);

    void setAvatarPath(const QString& path);
    void setDisplayName(const QString& name);
    void setDiameter(int diameter);

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString avatarPath_;
    QString displayName_;
    int diameter_ = 64;
};

} // namespace nexus::ui::profile
