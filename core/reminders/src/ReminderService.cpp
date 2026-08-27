#include "nexus/core/reminders/ReminderService.hpp"
#include "nexus/core/reminders/ReminderStore.hpp"
#include "nexus/core/scheduler/TaskScheduler.hpp"
#include "nexus/core/notifications/NotificationCenter.hpp"

#include <chrono>

namespace nexus::core::reminders {

ReminderService::ReminderService(std::shared_ptr<ReminderStore> store,
                                 std::shared_ptr<nexus::core::scheduler::TaskScheduler> scheduler,
                                 std::shared_ptr<nexus::core::notifications::NotificationCenter> notifications)
    : store_(std::move(store)), scheduler_(std::move(scheduler)), notifications_(std::move(notifications)) {}

void ReminderService::start() {
    if (!store_) return;
    for (const auto& reminder : store_->listPending()) {
        scheduleReminder(reminder.id, reminder.dueAtEpochMs);
    }
}

std::string ReminderService::addReminder(const std::string& title, const std::string& note,
                                         std::int64_t dueAtEpochMs, RecurrenceType recurrence) {
    if (!store_) return {};
    const Reminder created = store_->createReminder(title, note, dueAtEpochMs, recurrence);
    scheduleReminder(created.id, created.dueAtEpochMs);
    return created.id;
}

void ReminderService::cancelReminder(const std::string& id) {
    if (scheduler_) {
        scheduler_->cancelTask("reminder:" + id);
    }
    if (store_) {
        store_->deleteReminder(id);
    }
}

void ReminderService::scheduleReminder(const std::string& id, std::int64_t dueAtEpochMs) {
    if (!scheduler_) return;

    const auto when = std::chrono::system_clock::time_point(std::chrono::milliseconds(dueAtEpochMs));
    // Capture `id` by value — the callback outlives this call and may run
    // on the scheduler's worker thread well after the caller returns.
    scheduler_->scheduleAt("reminder:" + id, "Reminder", when, [this, id]() { onReminderDue(id); });
}

void ReminderService::onReminderDue(const std::string& id) {
    if (!store_) return;

    auto reminder = store_->findReminder(id);
    if (!reminder.has_value()) {
        // Deleted/cancelled between being scheduled and firing.
        return;
    }

    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now().time_since_epoch())
                         .count();

    if (notifications_) {
        notifications_->notify(nexus::core::notifications::NotificationLevel::Info, reminder->title,
                               reminder->note, /*persistent=*/true);
    }

    store_->markFired(id, now);

    // Recurring reminders need their next occurrence scheduled; one-shot
    // reminders were removed from the "pending" set by markFired() and
    // don't need rescheduling.
    if (reminder->recurrence != RecurrenceType::None) {
        auto refreshed = store_->findReminder(id);
        if (refreshed.has_value()) {
            scheduleReminder(id, refreshed->dueAtEpochMs);
        }
    }
}

} // namespace nexus::core::reminders
