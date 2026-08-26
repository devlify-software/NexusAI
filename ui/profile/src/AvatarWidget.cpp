#include "nexus/ui/profile/AvatarWidget.hpp"

#include "nexus/core/profile/Initials.hpp"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace nexus::ui::profile {

AvatarWidget::AvatarWidget(QWidget* parent) : QWidget(parent) {
    setDiameter(64);
}

void AvatarWidget::setAvatarPath(const QString& path) {
    avatarPath_ = path;
    update();
}

void AvatarWidget::setDisplayName(const QString& name) {
    displayName_ = name;
    update();
}

void AvatarWidget::setDiameter(int diameter) {
    diameter_ = diameter;
    setFixedSize(diameter_, diameter_);
    update();
}

QSize AvatarWidget::sizeHint() const {
    return {diameter_, diameter_};
}

void AvatarWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QPainterPath clipPath;
    clipPath.addEllipse(0, 0, diameter_, diameter_);
    painter.setClipPath(clipPath);

    QPixmap pixmap;
    const bool hasImage = !avatarPath_.isEmpty() && pixmap.load(avatarPath_);

    if (hasImage) {
        const QPixmap scaled =
            pixmap.scaled(diameter_, diameter_, Qt::KeepAspectRatioByExpanding,
                         Qt::SmoothTransformation);
        // Center-crop: draw the scaled pixmap offset so its center aligns
        // with the widget's center, letting the circular clip do the rest.
        const int offsetX = (scaled.width() - diameter_) / 2;
        const int offsetY = (scaled.height() - diameter_) / 2;
        painter.drawPixmap(-offsetX, -offsetY, scaled);
        return;
    }

    // Fallback: a deterministic color (from a hash of the name) plus
    // initials, so the same name always renders the same fallback avatar.
    const auto nameHash = static_cast<uint>(qHash(displayName_));
    const int hue = static_cast<int>(nameHash % 360);
    const QColor background = QColor::fromHsv(hue, 130, 200);

    painter.setPen(Qt::NoPen);
    painter.setBrush(background);
    painter.drawEllipse(0, 0, diameter_, diameter_);

    painter.setPen(Qt::white);
    QFont font = painter.font();
    font.setPointSizeF(diameter_ / 2.6);
    font.setBold(true);
    painter.setFont(font);

    const auto initials =
        core::profile::computeInitials(displayName_.toStdString());
    painter.drawText(rect(), Qt::AlignCenter, QString::fromStdString(initials));
}

} // namespace nexus::ui::profile
