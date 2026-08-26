#pragma once

#include <QWidget>

#include <memory>

#include "nexus/core/notifications/Notification.hpp"

namespace nexus::core::notifications {
class NotificationCenter;
}

namespace nexus::ui::notifications {

/// Floating stack of transient toast popups, anchored to the bottom-right
/// corner of `parent`. Connects to NotificationCenter::notificationPosted
/// and shows a toast for each non-silent notification; persistent
/// notifications stay until dismissed, non-persistent ones auto-dismiss.
///
/// This widget only ever shows *new* toasts as they're posted — it does
/// not replay history on construction, since that's what the notification
/// history panel is for.
class ToastOverlay final : public QWidget {
    Q_OBJECT

public:
    ToastOverlay(std::shared_ptr<core::notifications::NotificationCenter> center,
                QWidget* parent);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onNotificationPosted(nexus::core::notifications::Notification notification);

private:
    void showToast(const core::notifications::Notification& notification);
    void repositionToasts();

    std::shared_ptr<core::notifications::NotificationCenter> center_;
};

} // namespace nexus::ui::notifications
