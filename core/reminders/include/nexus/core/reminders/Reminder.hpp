#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace nexus::core::reminders {

/// How a reminder repeats after it fires. `None` means one-shot: it's
/// marked fired and never scheduled again.
enum class RecurrenceType { None, Daily, Weekly, Monthly };

[[nodiscard]] std::string recurrenceToString(RecurrenceType type);
[[nodiscard]] RecurrenceType recurrenceFromString(const std::string& value);

/// Parses an ISO 8601 UTC timestamp like "2026-09-05T09:00:00Z" (a "Z" or
/// any other trailing suffix is ignored — the value is always treated as
/// UTC) into epoch milliseconds. Returns std::nullopt if `text` doesn't
/// match "YYYY-MM-DDTHH:MM:SS". Deliberately dependency-free (no
/// std::chrono::parse / no locale-sensitive strptime) so it behaves the
/// same regardless of the host's locale or timezone — this is what lets
/// the AI tool layer (see Application::bootstrap's set_reminder tool) turn
/// a date the model produces into an absolute due time.
[[nodiscard]] std::optional<std::int64_t> parseIso8601Utc(const std::string& text);

/// A single "remember this on <date/time>" reminder.
struct Reminder {
    std::string id;
    std::string title;
    std::string note;
    std::int64_t dueAtEpochMs = 0; // absolute UTC time the reminder is due
    RecurrenceType recurrence = RecurrenceType::None;
    /// True once a one-shot reminder has fired. Recurring reminders never
    /// set this — markFired() advances dueAtEpochMs to the next occurrence
    /// and leaves them pending instead. See ReminderStore::markFired().
    bool fired = false;
    std::int64_t createdAtEpochMs = 0;
    std::int64_t updatedAtEpochMs = 0;
};

} // namespace nexus::core::reminders
