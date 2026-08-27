#pragma once

#include <memory>
#include <string>

#include "nexus/core/reminders/Reminder.hpp"

namespace nexus::core::scheduler {
class TaskScheduler;
}

namespace nexus::core::notifications {
class NotificationCenter;
}

namespace nexus::core::reminders {

class ReminderStore;

/// Bridges ReminderStore (persistence) with TaskScheduler (absolute-time
/// firing) and NotificationCenter (surfacing the reminder to the user).
///
/// start() loads every pending reminder from the store and schedules it —
/// call this once during startup, after the scheduler exists, so reminders
/// created in a previous run actually fire again. addReminder() persists a
/// new reminder *and* schedules it immediately, so reminders created while
/// the app is running don't need a restart to take effect.
class ReminderService final {
public:
    ReminderService(std::shared_ptr<ReminderStore> store,
                    std::shared_ptr<nexus::core::scheduler::TaskScheduler> scheduler,
                    std::shared_ptr<nexus::core::notifications::NotificationCenter> notifications);

    /// Loads and schedules every currently-pending reminder against the
    /// scheduler. Safe to call even if there are none.
    void start();

    /// Persists a new reminder due at `dueAtEpochMs` (absolute UTC epoch
    /// milliseconds) and schedules it right away. Returns the new
    /// reminder's id.
    std::string addReminder(const std::string& title, const std::string& note,
                            std::int64_t dueAtEpochMs, RecurrenceType recurrence);

    /// Cancels a pending reminder's scheduled firing and deletes it.
    void cancelReminder(const std::string& id);

private:
    void scheduleReminder(const std::string& id, std::int64_t dueAtEpochMs);
    void onReminderDue(const std::string& id);

    std::shared_ptr<ReminderStore> store_;
    std::shared_ptr<nexus::core::scheduler::TaskScheduler> scheduler_;
    std::shared_ptr<nexus::core::notifications::NotificationCenter> notifications_;
};

} // namespace nexus::core::reminders
