#include "nexus/core/reminders/ReminderStore.hpp"
#include "nexus/core/database/DatabaseManager.hpp"

#include <algorithm>
#include <chrono>
#include <sqlite3.h>

namespace nexus::core::reminders {

namespace {
constexpr std::int64_t kMsPerDay = 24LL * 60 * 60 * 1000;
constexpr std::int64_t kMsPerWeek = 7 * kMsPerDay;
// Approximation — a fixed 30-day step, not calendar-month-aware. Good
// enough for "remind me monthly"; a calendar-accurate month rollover is a
// core/utils concern for a later phase.
constexpr std::int64_t kMsPerMonthApprox = 30 * kMsPerDay;
} // namespace

ReminderStore::ReminderStore(std::shared_ptr<database::DatabaseManager> db) : db_(std::move(db)) {
    if (db_) {
        db_->migrate(3);
        loadFromDatabase();
    }
}

std::int64_t ReminderStore::nowEpochMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::int64_t ReminderStore::advanceToNextOccurrence(std::int64_t dueAtEpochMs,
                                                     RecurrenceType recurrence,
                                                     std::int64_t afterEpochMs) {
    std::int64_t step = kMsPerDay;
    switch (recurrence) {
        case RecurrenceType::Daily: step = kMsPerDay; break;
        case RecurrenceType::Weekly: step = kMsPerWeek; break;
        case RecurrenceType::Monthly: step = kMsPerMonthApprox; break;
        case RecurrenceType::None: return dueAtEpochMs;
    }

    std::int64_t next = dueAtEpochMs;
    // Jump forward in whole steps until strictly after `afterEpochMs`, so a
    // reminder that was overdue while the app was closed jumps to its next
    // real occurrence instead of firing once per missed period.
    while (next <= afterEpochMs) {
        next += step;
    }
    return next;
}

void ReminderStore::loadFromDatabase() {
    if (!db_ || !db_->handle()) return;

    const char* sql =
        "SELECT id, title, note, due_at, recurrence, fired, created_at, updated_at FROM reminders;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Reminder r;
            r.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            r.title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            const unsigned char* noteText = sqlite3_column_text(stmt, 2);
            r.note = noteText ? reinterpret_cast<const char*>(noteText) : "";
            r.dueAtEpochMs = sqlite3_column_int64(stmt, 3);
            r.recurrence = recurrenceFromString(
                reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4)));
            r.fired = sqlite3_column_int(stmt, 5) != 0;
            r.createdAtEpochMs = sqlite3_column_int64(stmt, 6);
            r.updatedAtEpochMs = sqlite3_column_int64(stmt, 7);

            reminders_.push_back(r);

            if (r.id.rfind("reminder-", 0) == 0) {
                try {
                    int seq = std::stoi(r.id.substr(9));
                    nextSeq_ = std::max(nextSeq_, seq + 1);
                } catch (...) {}
            }
        }
        sqlite3_finalize(stmt);
    }
}

std::string ReminderStore::nextId() {
    return "reminder-" + std::to_string(nextSeq_++);
}

Reminder ReminderStore::createReminder(std::string title, std::string note,
                                       std::int64_t dueAtEpochMs, RecurrenceType recurrence) {
    std::scoped_lock lock(mutex_);

    Reminder r;
    r.id = nextId();
    r.title = std::move(title);
    r.note = std::move(note);
    r.dueAtEpochMs = dueAtEpochMs;
    r.recurrence = recurrence;
    r.fired = false;
    r.createdAtEpochMs = nowEpochMs();
    r.updatedAtEpochMs = r.createdAtEpochMs;

    reminders_.push_back(r);

    if (db_ && db_->handle()) {
        const char* sql =
            "INSERT INTO reminders (id, title, note, due_at, recurrence, fired, created_at, updated_at) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            const std::string recurrenceStr = recurrenceToString(r.recurrence);
            sqlite3_bind_text(stmt, 1, r.id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, r.title.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, r.note.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 4, r.dueAtEpochMs);
            sqlite3_bind_text(stmt, 5, recurrenceStr.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 6, r.fired ? 1 : 0);
            sqlite3_bind_int64(stmt, 7, r.createdAtEpochMs);
            sqlite3_bind_int64(stmt, 8, r.updatedAtEpochMs);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }

    return r;
}

void ReminderStore::deleteReminder(const std::string& id) {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(reminders_.begin(), reminders_.end(),
                           [&](const Reminder& r) { return r.id == id; });
    if (it == reminders_.end()) {
        throw ReminderNotFoundError(id);
    }
    reminders_.erase(it);

    if (db_ && db_->handle()) {
        const char* sql = "DELETE FROM reminders WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

std::optional<Reminder> ReminderStore::findReminder(const std::string& id) const {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(reminders_.begin(), reminders_.end(),
                           [&](const Reminder& r) { return r.id == id; });
    if (it == reminders_.end()) {
        return std::nullopt;
    }
    return *it;
}

std::vector<Reminder> ReminderStore::listAll() const {
    std::scoped_lock lock(mutex_);
    std::vector<Reminder> list = reminders_;
    std::sort(list.begin(), list.end(),
             [](const Reminder& a, const Reminder& b) { return a.dueAtEpochMs < b.dueAtEpochMs; });
    return list;
}

std::vector<Reminder> ReminderStore::listPending() const {
    std::scoped_lock lock(mutex_);
    std::vector<Reminder> list;
    for (const auto& r : reminders_) {
        if (!r.fired) {
            list.push_back(r);
        }
    }
    std::sort(list.begin(), list.end(),
             [](const Reminder& a, const Reminder& b) { return a.dueAtEpochMs < b.dueAtEpochMs; });
    return list;
}

void ReminderStore::markFired(const std::string& id, std::int64_t firedAtEpochMs) {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(reminders_.begin(), reminders_.end(),
                           [&](const Reminder& r) { return r.id == id; });
    if (it == reminders_.end()) {
        throw ReminderNotFoundError(id);
    }

    if (it->recurrence == RecurrenceType::None) {
        it->fired = true;
    } else {
        it->dueAtEpochMs = advanceToNextOccurrence(it->dueAtEpochMs, it->recurrence, firedAtEpochMs);
        it->fired = false;
    }
    it->updatedAtEpochMs = nowEpochMs();

    if (db_ && db_->handle()) {
        const char* sql = "UPDATE reminders SET due_at = ?, fired = ?, updated_at = ? WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int64(stmt, 1, it->dueAtEpochMs);
            sqlite3_bind_int(stmt, 2, it->fired ? 1 : 0);
            sqlite3_bind_int64(stmt, 3, it->updatedAtEpochMs);
            sqlite3_bind_text(stmt, 4, id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

} // namespace nexus::core::reminders
