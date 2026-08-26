#include "nexus/core/notifications/NotificationCenter.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>

namespace nexus::core::notifications {

namespace {
std::string toLower(std::string_view s) {
    std::string result(s);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}
} // namespace

NotificationCenter::NotificationCenter(QObject* parent) : QObject(parent) {}

std::int64_t NotificationCenter::nowEpochMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
              std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::string NotificationCenter::nextId() {
    return "notif-" + std::to_string(nextSeq_++);
}

std::string NotificationCenter::notify(NotificationLevel level, std::string title,
                                       std::string message, bool persistent,
                                       std::optional<NotificationAction> action) {
    std::string resultId;
    Notification toEmit;
    bool isNewEntry = false;
    bool silentSnapshot = false;

    {
        std::scoped_lock lock(mutex_);
        silentSnapshot = silentMode_;

        // Merge into the most recent still-active entry with the same
        // level+title, if any, instead of creating a duplicate.
        auto it = std::find_if(notifications_.rbegin(), notifications_.rend(),
                               [&](const Notification& n) {
                                   return !n.dismissed && n.level == level && n.title == title;
                               });

        if (it != notifications_.rend()) {
            it->count += 1;
            it->message = std::move(message);
            it->lastUpdatedEpochMs = nowEpochMs();
            it->action = std::move(action);
            resultId = it->id;
            toEmit = *it;
        } else {
            Notification notification;
            notification.id = nextId();
            notification.level = level;
            notification.title = std::move(title);
            notification.message = std::move(message);
            notification.persistent = persistent;
            notification.createdAtEpochMs = nowEpochMs();
            notification.lastUpdatedEpochMs = notification.createdAtEpochMs;
            notification.action = std::move(action);

            notifications_.push_back(notification);
            resultId = notification.id;
            toEmit = notification;
            isNewEntry = true;
        }
    }

    (void)isNewEntry;
    if (!silentSnapshot) {
        emit notificationPosted(toEmit);
    }
    return resultId;
}

void NotificationCenter::dismiss(const std::string& id) {
    {
        std::scoped_lock lock(mutex_);
        auto it = std::find_if(notifications_.begin(), notifications_.end(),
                               [&](const Notification& n) { return n.id == id; });
        if (it == notifications_.end()) {
            return;
        }
        it->dismissed = true;
    }
    emit notificationDismissed(QString::fromStdString(id));
}

void NotificationCenter::dismissAll() {
    std::vector<std::string> dismissedIds;
    {
        std::scoped_lock lock(mutex_);
        for (auto& notification : notifications_) {
            if (!notification.dismissed) {
                notification.dismissed = true;
                dismissedIds.push_back(notification.id);
            }
        }
    }
    for (const auto& id : dismissedIds) {
        emit notificationDismissed(QString::fromStdString(id));
    }
}

bool NotificationCenter::silentMode() const {
    std::scoped_lock lock(mutex_);
    return silentMode_;
}

void NotificationCenter::setSilentMode(bool silent) {
    {
        std::scoped_lock lock(mutex_);
        if (silentMode_ == silent) {
            return;
        }
        silentMode_ = silent;
    }
    emit silentModeChanged(silent);
}

std::vector<Notification> NotificationCenter::history() const {
    std::scoped_lock lock(mutex_);
    std::vector<Notification> result(notifications_.rbegin(), notifications_.rend());
    return result;
}

std::vector<Notification> NotificationCenter::active() const {
    std::scoped_lock lock(mutex_);
    std::vector<Notification> result;
    for (const auto& notification : notifications_) {
        if (!notification.dismissed) {
            result.push_back(notification);
        }
    }
    std::sort(result.begin(), result.end(), [](const Notification& a, const Notification& b) {
        if (a.level != b.level) {
            return a.level > b.level; // Critical (highest enum value) first
        }
        return a.lastUpdatedEpochMs > b.lastUpdatedEpochMs;
    });
    return result;
}

std::vector<Notification> NotificationCenter::search(std::string_view query) const {
    std::scoped_lock lock(mutex_);
    const auto needle = toLower(query);
    std::vector<Notification> result;
    for (auto it = notifications_.rbegin(); it != notifications_.rend(); ++it) {
        if (needle.empty() || toLower(it->title).find(needle) != std::string::npos ||
            toLower(it->message).find(needle) != std::string::npos) {
            result.push_back(*it);
        }
    }
    return result;
}

void NotificationCenter::clearHistory() {
    std::scoped_lock lock(mutex_);
    notifications_.clear();
}

} // namespace nexus::core::notifications
