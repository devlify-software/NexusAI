#pragma once

#include <filesystem>
#include <memory>
#include <mutex>
#include <sqlite3.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace nexus::core::database {

/// Thrown on SQLite errors or migration failures.
class DatabaseError final : public std::runtime_error {
public:
    explicit DatabaseError(const std::string& message) : std::runtime_error(message) {}
};

/// Thread-safe SQLite database manager providing WAL mode, schema version tracking,
/// migration execution, and statement execution.
class DatabaseManager final {
public:
    explicit DatabaseManager(const std::filesystem::path& dbPath);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    /// Executes raw DDL or DML statements without returned rows.
    void execute(const std::string& sql);

    /// Current database schema version from `schema_migrations` table.
    [[nodiscard]] int schemaVersion() const;

    /// Runs pending migrations up to `targetVersion`.
    void migrate(int targetVersion = 1);

    /// Copies the entire live database to `destPath` using SQLite's online
    /// backup API, so it's safe to call while the app is running and other
    /// threads may be reading/writing (WAL mode makes this consistent
    /// without blocking writers for more than the single backup step).
    /// Creates `destPath`'s parent directories if needed.
    /// @throws DatabaseError if the backup can't be opened or doesn't
    /// complete cleanly.
    void backupTo(const std::filesystem::path& destPath) const;

    /// The reverse of backupTo(): overwrites the live database's contents
    /// with the contents of the backup file at `sourcePath`, in place,
    /// using the same SQLite online backup API (source and destination
    /// are just swapped).
    ///
    /// Important: this only touches the on-disk/in-SQLite state. Every
    /// store built on top of DatabaseManager (ConversationStore,
    /// ReminderStore, MemoryFactStore, AgentMemoryStore, ...) keeps its
    /// own in-memory cache loaded at construction time, and none of them
    /// are notified when the underlying data changes out from under them
    /// this way. A restore is only safe to treat as "done" after an
    /// application restart — callers (see BackupManager::restoreFromBackup)
    /// are responsible for making that requirement obvious to the user.
    /// @throws DatabaseError if `sourcePath` can't be opened as a database
    /// or the restore doesn't complete cleanly.
    void restoreFrom(const std::filesystem::path& sourcePath);

    /// Raw SQLite handle access for prepared statement helpers.
    [[nodiscard]] sqlite3* handle() const noexcept { return db_; }

private:
    void initPragmas();
    void createMigrationTable();

    mutable std::mutex mutex_;
    sqlite3* db_ = nullptr;
    std::filesystem::path dbPath_;
};

} // namespace nexus::core::database
