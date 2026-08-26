#pragma once

#include <QObject>

#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "nexus/core/notifications/Notification.hpp"

namespace nexus::core::notifications {

/// Central notification log. notify() always records to history_
/// (real, permanent record of what happened) and emits notificationPosted()
/// for the UI to show a toast — *unless* silent mode is on, in which case
/// the notification is still recorded but no "show a toast" signal fires.
/// Silent mode never hides notifications from history/search, only from
/// the transient popup.
///
/// Thread-safe for the data it owns, but signals are expected to be
/// consumed on the thread that owns this object (no cross-thread queued
/// connections are set up here).
class NotificationCenter final : public QObject {
    Q_OBJECT

public:
    explicit NotificationCenter(QObject* parent = nullptr);

    /// Posts a notification. If the most recent still-active notification
    /// has the same level and title, this increments its count and updates
    /// its message/timestamp instead of creating a new entry.
    /// Returns the id of the (possibly pre-existing, now-updated) entry.
    std::string notify(NotificationLevel level, std::string title, std::string message,
                       bool persistent = false,
                       std::optional<NotificationAction> action = std::nullopt);

    void dismiss(const std::string& id);
    void dismissAll();

    [[nodiscard]] bool silentMode() const;
    void setSilentMode(bool silent);

    /// All notifications ever posted (dismissed or not), most recent first.
    [[nodiscard]] std::vector<Notification> history() const;

    /// Only the not-yet-dismissed notifications, sorted by level
    /// (Critical first) and then by most-recently-updated.
    [[nodiscard]] std::vector<Notification> active() const;

    /// Case-insensitive substring match against title and message, across
    /// full history (dismissed or not).
    [[nodiscard]] std::vector<Notification> search(std::string_view query) const;

    void clearHistory();

signals:
    /// Fired when a *new* toast should be shown — not fired for a
    /// duplicate that only incremented an existing entry's count, and not
    /// fired at all while silentMode() is true.
    void notificationPosted(nexus::core::notifications::Notification notification);
    void notificationDismissed(QString id);
    void silentModeChanged(bool silent);

private:
    [[nodiscard]] static std::int64_t nowEpochMs();
    [[nodiscard]] std::string nextId();

    mutable std::mutex mutex_;
    std::vector<Notification> notifications_;
    bool silentMode_ = false;
    int nextSeq_ = 1;
};

} // namespace nexus::core::notifications
