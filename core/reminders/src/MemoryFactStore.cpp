#include "nexus/core/reminders/MemoryFactStore.hpp"
#include "nexus/core/database/DatabaseManager.hpp"

#include <algorithm>
#include <chrono>
#include <sqlite3.h>

namespace nexus::core::reminders {

MemoryFactStore::MemoryFactStore(std::shared_ptr<database::DatabaseManager> db) : db_(std::move(db)) {
    if (db_) {
        db_->migrate(3);
        loadFromDatabase();
    }
}

std::int64_t MemoryFactStore::nowEpochMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

void MemoryFactStore::loadFromDatabase() {
    if (!db_ || !db_->handle()) return;

    const char* sql = "SELECT fact_key, fact_value, created_at, updated_at FROM memory_facts;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            MemoryFact f;
            f.key = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            f.value = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            f.createdAtEpochMs = sqlite3_column_int64(stmt, 2);
            f.updatedAtEpochMs = sqlite3_column_int64(stmt, 3);
            facts_[f.key] = f;
        }
        sqlite3_finalize(stmt);
    }
}

void MemoryFactStore::remember(const std::string& key, const std::string& value) {
    std::scoped_lock lock(mutex_);

    const auto now = nowEpochMs();
    auto existing = facts_.find(key);
    const std::int64_t createdAt = existing != facts_.end() ? existing->second.createdAtEpochMs : now;

    MemoryFact f;
    f.key = key;
    f.value = value;
    f.createdAtEpochMs = createdAt;
    f.updatedAtEpochMs = now;
    facts_[key] = f;

    if (db_ && db_->handle()) {
        const char* sql =
            "INSERT INTO memory_facts (fact_key, fact_value, created_at, updated_at) VALUES (?, ?, ?, ?) "
            "ON CONFLICT(fact_key) DO UPDATE SET fact_value = excluded.fact_value, updated_at = excluded.updated_at;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, f.key.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, f.value.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 3, f.createdAtEpochMs);
            sqlite3_bind_int64(stmt, 4, f.updatedAtEpochMs);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

std::optional<std::string> MemoryFactStore::recall(const std::string& key) const {
    std::scoped_lock lock(mutex_);
    auto it = facts_.find(key);
    if (it == facts_.end()) {
        return std::nullopt;
    }
    return it->second.value;
}

std::vector<MemoryFact> MemoryFactStore::listAll() const {
    std::scoped_lock lock(mutex_);
    std::vector<MemoryFact> list;
    list.reserve(facts_.size());
    for (const auto& [_, fact] : facts_) {
        list.push_back(fact);
    }
    std::sort(list.begin(), list.end(), [](const MemoryFact& a, const MemoryFact& b) {
        return a.updatedAtEpochMs > b.updatedAtEpochMs;
    });
    return list;
}

void MemoryFactStore::forget(const std::string& key) {
    std::scoped_lock lock(mutex_);
    facts_.erase(key);

    if (db_ && db_->handle()) {
        const char* sql = "DELETE FROM memory_facts WHERE fact_key = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

void MemoryFactStore::forgetAll() {
    std::scoped_lock lock(mutex_);
    facts_.clear();

    if (db_ && db_->handle()) {
        const char* sql = "DELETE FROM memory_facts;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

} // namespace nexus::core::reminders
