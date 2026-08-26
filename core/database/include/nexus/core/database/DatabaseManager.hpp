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
