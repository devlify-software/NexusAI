#pragma once

#include <QMetaType>

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace nexus::core::notifications {

/// Severity/category of a notification. Also used as an implicit priority
/// ordering (Critical > Error > Warning > Success > Info) — see
/// NotificationCenter::active(), which sorts by this. A separate numeric
/// priority field was deliberately not added: a priority disconnected from
/// severity would just invite the two to disagree with each other.
enum class NotificationLevel { Info, Success, Warning, Error, Critical };

/// An optional action button shown alongside a notification.
struct NotificationAction {
    std::string label;
    std::function<void()> callback;
};

/// A single notification. `count` tracks consecutive duplicates (same
/// level + title posted again before the first was dismissed) that
/// NotificationCenter::notify() merges into one entry rather than creating
/// a new one each time — real toast systems do this to avoid a wall of
/// identical "Layout saved" notifications.
struct Notification {
    std::string id;
    NotificationLevel level = NotificationLevel::Info;
    std::string title;
    std::string message;
    bool persistent = false; // if false, the UI auto-dismisses it after a timeout
    bool dismissed = false;
    int count = 1;
    std::int64_t createdAtEpochMs = 0;
    std::int64_t lastUpdatedEpochMs = 0;
    std::optional<NotificationAction> action;
};

} // namespace nexus::core::notifications

Q_DECLARE_METATYPE(nexus::core::notifications::Notification)
