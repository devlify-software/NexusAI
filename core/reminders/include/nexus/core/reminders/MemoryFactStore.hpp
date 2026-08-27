#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexus::core::database {
class DatabaseManager;
}

namespace nexus::core::reminders {

/// A single remembered fact: "remember that <value>", filed under `key`.
struct MemoryFact {
    std::string key;
    std::string value;
    std::int64_t createdAtEpochMs = 0;
    std::int64_t updatedAtEpochMs = 0;
};

/// Thread-safe, general-purpose "remember this" key/value store, for facts
/// the user wants kept that aren't tied to a due date/time (use
/// ReminderStore for those — e.g. "remind me on the 5th").
///
/// Persists to SQLite (via DatabaseManager) so facts survive an
/// application restart. Constructed without a DatabaseManager it behaves
/// as an in-memory-only store, which is what the unit tests use.
class MemoryFactStore final {
public:
    MemoryFactStore() = default;
    explicit MemoryFactStore(std::shared_ptr<nexus::core::database::DatabaseManager> db);

    /// Remembers `value` under `key`, overwriting any prior value for that
    /// key.
    void remember(const std::string& key, const std::string& value);

    [[nodiscard]] std::optional<std::string> recall(const std::string& key) const;

    /// All remembered facts, most recently updated first.
    [[nodiscard]] std::vector<MemoryFact> listAll() const;

    void forget(const std::string& key);
    void forgetAll();

private:
    void loadFromDatabase();
    [[nodiscard]] static std::int64_t nowEpochMs();

    mutable std::mutex mutex_;
    std::shared_ptr<nexus::core::database::DatabaseManager> db_;
    std::unordered_map<std::string, MemoryFact> facts_;
};

} // namespace nexus::core::reminders
