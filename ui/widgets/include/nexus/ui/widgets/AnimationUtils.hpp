#pragma once

#include <QWidget>

#include <functional>

QT_BEGIN_NAMESPACE
class QPropertyAnimation;
QT_END_NAMESPACE

namespace nexus::ui::widgets {

/// Reusable widget fade animations, built on QGraphicsOpacityEffect +
/// QPropertyAnimation. Each function creates the opacity effect if the
/// widget doesn't already have one, starts the animation with
/// DeleteWhenStopped (the caller doesn't need to manage its lifetime),
/// and returns the (already-started) animation pointer so a caller who
/// wants to inspect or further connect to it can — but it must not be
/// deleted by the caller.
namespace animation {

/// Fades `widget` from fully transparent to fully opaque.
QPropertyAnimation* fadeIn(QWidget* widget, int durationMs = 200,
                          std::function<void()> onFinished = {});

/// Fades `widget` from its current opacity to fully transparent. Note:
/// this does not hide/delete the widget itself — pass a callback via
/// `onFinished` to do that once the fade completes (e.g. `widget->hide()`
/// or `widget->deleteLater()`).
QPropertyAnimation* fadeOut(QWidget* widget, int durationMs = 200,
                           std::function<void()> onFinished = {});

} // namespace animation

} // namespace nexus::ui::widgets
