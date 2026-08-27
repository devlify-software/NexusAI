#pragma once

#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "nexus/core/reminders/Reminder.hpp"

namespace nexus::core::database {
class DatabaseManager;
}

namespace nexus::core::reminders {

/// Thrown when an operation references a reminder id that doesn't exist.
class ReminderNotFoundError final : public std::out_of_range {
public:
    explicit ReminderNotFoundError(const std::string& id)
        : std::out_of_range("No reminder with id: " + id) {}
};

/// Thread-safe store of date/time reminders — "remember this on <date/time>".
///
/// Persists to SQLite (via DatabaseManager) so reminders survive an
/// application restart. Constructed without a DatabaseManager it behaves
/// as an in-memory-only store, which is what the unit tests use.
///
/// This store only owns *persistence*. Actually firing a reminder at the
/// right wall-clock time and surfacing it to the user is ReminderService's
/// job — see ReminderService, which wraps this store together with
/// TaskScheduler and NotificationCenter.
class ReminderStore final {
public:
    ReminderStore() = default;
    explicit ReminderStore(std::shared_ptr<nexus::core::database::DatabaseManager> db);

    /// Creates and persists a new reminder due at `dueAtEpochMs` (absolute
    /// UTC time, milliseconds since epoch).
    Reminder createReminder(std::string title, std::string note,
                            std::int64_t dueAtEpochMs,
                            RecurrenceType recurrence = RecurrenceType::None);

    void deleteReminder(const std::string& id);

    [[nodiscard]] std::optional<Reminder> findReminder(const std::string& id) const;

    /// All reminders (fired or not), soonest due first.
    [[nodiscard]] std::vector<Reminder> listAll() const;

    /// Reminders that haven't fired yet, soonest due first. This is what
    /// ReminderService loads and (re)schedules on startup.
    [[nodiscard]] std::vector<Reminder> listPending() const;

    /// Records that a reminder fired at `firedAtEpochMs`. A one-shot
    /// reminder (RecurrenceType::None) is marked fired and stops being
    /// "pending". A recurring reminder instead has its dueAtEpochMs
    /// advanced to the next occurrence strictly after firedAtEpochMs (so a
    /// reminder that was overdue while the app was closed jumps forward
    /// rather than firing a backlog of missed occurrences) and stays
    /// pending.
    /// @throws ReminderNotFoundError if `id` doesn't exist.
    void markFired(const std::string& id, std::int64_t firedAtEpochMs);

private:
    void loadFromDatabase();
    [[nodiscard]] std::string nextId();
    [[nodiscard]] static std::int64_t nowEpochMs();
    [[nodiscard]] static std::int64_t advanceToNextOccurrence(std::int64_t dueAtEpochMs,
                                                              RecurrenceType recurrence,
                                                              std::int64_t afterEpochMs);

    mutable std::mutex mutex_;
    std::shared_ptr<nexus::core::database::DatabaseManager> db_;
    std::vector<Reminder> reminders_;
    int nextSeq_ = 1;
};

} // namespace nexus::core::reminders
