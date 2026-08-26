#include "nexus/ui/widgets/AnimationUtils.hpp"

#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>

namespace nexus::ui::widgets::animation {

namespace {

QGraphicsOpacityEffect* ensureOpacityEffect(QWidget* widget) {
    auto* existing = qobject_cast<QGraphicsOpacityEffect*>(widget->graphicsEffect());
    if (existing != nullptr) {
        return existing;
    }
    auto* effect = new QGraphicsOpacityEffect(widget);
    widget->setGraphicsEffect(effect);
    return effect;
}

QPropertyAnimation* animateOpacity(QWidget* widget, double from, double to, int durationMs,
                                   std::function<void()> onFinished) {
    auto* effect = ensureOpacityEffect(widget);
    effect->setOpacity(from);

    auto* animation = new QPropertyAnimation(effect, "opacity");
    animation->setDuration(durationMs);
    animation->setStartValue(from);
    animation->setEndValue(to);

    if (onFinished) {
        QObject::connect(animation, &QPropertyAnimation::finished, widget, onFinished);
    }

    animation->start(QAbstractAnimation::DeleteWhenStopped);
    return animation;
}

} // namespace

QPropertyAnimation* fadeIn(QWidget* widget, int durationMs, std::function<void()> onFinished) {
    return animateOpacity(widget, 0.0, 1.0, durationMs, std::move(onFinished));
}

QPropertyAnimation* fadeOut(QWidget* widget, int durationMs, std::function<void()> onFinished) {
    auto* effect = ensureOpacityEffect(widget);
    return animateOpacity(widget, effect->opacity(), 0.0, durationMs, std::move(onFinished));
}

} // namespace nexus::ui::widgets::animation
