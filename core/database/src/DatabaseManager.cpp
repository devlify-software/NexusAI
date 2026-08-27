#include "nexus/core/database/DatabaseManager.hpp"

#include <format>
#include <iostream>
#include "nexus/core/logging/Logger.hpp"

namespace nexus::core::database {

DatabaseManager::DatabaseManager(const std::filesystem::path& dbPath) : dbPath_(dbPath) {
    if (!dbPath_.parent_path().empty()) {
        std::filesystem::create_directories(dbPath_.parent_path());
    }

    int rc = sqlite3_open(dbPath_.string().c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::string errStr = db_ ? sqlite3_errmsg(db_) : "Failed to allocate sqlite db handle";
        if (db_) {
            sqlite3_close(db_);
            db_ = nullptr;
        }
        throw DatabaseError("Failed to open database at " + dbPath_.string() + ": " + errStr);
    }

    initPragmas();
    createMigrationTable();
}

DatabaseManager::~DatabaseManager() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

void DatabaseManager::initPragmas() {
    execute("PRAGMA journal_mode = WAL;");
    execute("PRAGMA foreign_keys = ON;");
    execute("PRAGMA synchronous = NORMAL;");
}

void DatabaseManager::execute(const std::string& sql) {
    std::lock_guard<std::mutex> lock(mutex_);
    char* errMsgs = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsgs);
    if (rc != SQLITE_OK) {
        std::string err = errMsgs ? errMsgs : "Unknown SQLite error";
        sqlite3_free(errMsgs);
        throw DatabaseError("Failed to execute SQL [" + sql + "]: " + err);
    }
}

void DatabaseManager::createMigrationTable() {
    execute(
        "CREATE TABLE IF NOT EXISTS schema_migrations ("
        "  version INTEGER PRIMARY KEY,"
        "  applied_at TEXT NOT NULL DEFAULT (datetime('now'))"
        ");"
    );
}

int DatabaseManager::schemaVersion() const {
    std::lock_guard<std::mutex> lock(mutex_);
    const char* sql = "SELECT MAX(version) FROM schema_migrations;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return 0;
    }

    int version = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        if (sqlite3_column_type(stmt, 0) != SQLITE_NULL) {
            version = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    return version;
}

void DatabaseManager::migrate(int targetVersion) {
    int current = schemaVersion();
    if (current >= targetVersion) {
        return;
    }

    if (current < 1 && targetVersion >= 1) {
        execute("BEGIN TRANSACTION;");
        try {
            execute(
                "CREATE TABLE IF NOT EXISTS conversations ("
                "  id TEXT PRIMARY KEY,"
                "  title TEXT NOT NULL,"
                "  pinned INTEGER NOT NULL DEFAULT 0,"
                "  created_at INTEGER NOT NULL,"
                "  updated_at INTEGER NOT NULL"
                ");"
            );

            execute(
                "CREATE TABLE IF NOT EXISTS messages ("
                "  id TEXT PRIMARY KEY,"
                "  conversation_id TEXT NOT NULL,"
                "  role TEXT NOT NULL,"
                "  content TEXT NOT NULL,"
                "  timestamp INTEGER NOT NULL,"
                "  attachments_json TEXT NOT NULL DEFAULT '[]',"
                "  FOREIGN KEY(conversation_id) REFERENCES conversations(id) ON DELETE CASCADE"
                ");"
            );

            execute("CREATE INDEX IF NOT EXISTS idx_messages_conv ON messages(conversation_id, timestamp);");
            execute("INSERT INTO schema_migrations (version) VALUES (1);");
            execute("COMMIT;");
        } catch (...) {
            execute("ROLLBACK;");
            throw;
        }
    }

    if (current < 2 && targetVersion >= 2) {
        execute("BEGIN TRANSACTION;");
        try {
            execute(
                "CREATE TABLE IF NOT EXISTS agent_memories ("
                "  id TEXT PRIMARY KEY,"
                "  agent_id TEXT NOT NULL,"
                "  key TEXT NOT NULL,"
                "  value TEXT NOT NULL,"
                "  updated_at INTEGER NOT NULL"
                ");"
            );

            execute(
                "CREATE TABLE IF NOT EXISTS agent_tasks ("
                "  id TEXT PRIMARY KEY,"
                "  agent_id TEXT NOT NULL,"
                "  goal TEXT NOT NULL,"
                "  status TEXT NOT NULL,"
                "  steps_json TEXT NOT NULL DEFAULT '[]',"
                "  created_at INTEGER NOT NULL,"
                "  updated_at INTEGER NOT NULL"
                ");"
            );

            execute("CREATE INDEX IF NOT EXISTS idx_agent_memories ON agent_memories(agent_id, key);");
            execute("CREATE INDEX IF NOT EXISTS idx_agent_tasks ON agent_tasks(agent_id, status);");
            execute("INSERT INTO schema_migrations (version) VALUES (2);");
            execute("COMMIT;");
        } catch (...) {
            execute("ROLLBACK;");
            throw;
        }
    }

    if (current < 3 && targetVersion >= 3) {
        execute("BEGIN TRANSACTION;");
        try {
            execute(
                "CREATE TABLE IF NOT EXISTS reminders ("
                "  id TEXT PRIMARY KEY,"
                "  title TEXT NOT NULL,"
                "  note TEXT NOT NULL DEFAULT '',"
                "  due_at INTEGER NOT NULL,"
                "  recurrence TEXT NOT NULL DEFAULT 'none',"
                "  fired INTEGER NOT NULL DEFAULT 0,"
                "  created_at INTEGER NOT NULL,"
                "  updated_at INTEGER NOT NULL"
                ");"
            );

            execute(
                "CREATE TABLE IF NOT EXISTS memory_facts ("
                "  fact_key TEXT PRIMARY KEY,"
                "  fact_value TEXT NOT NULL,"
                "  created_at INTEGER NOT NULL,"
                "  updated_at INTEGER NOT NULL"
                ");"
            );

            execute("CREATE INDEX IF NOT EXISTS idx_reminders_due ON reminders(fired, due_at);");
            execute("INSERT INTO schema_migrations (version) VALUES (3);");
            execute("COMMIT;");
        } catch (...) {
            execute("ROLLBACK;");
            throw;
        }
    }
}

void DatabaseManager::backupTo(const std::filesystem::path& destPath) const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!destPath.parent_path().empty()) {
        std::filesystem::create_directories(destPath.parent_path());
    }

    sqlite3* destDb = nullptr;
    int rc = sqlite3_open(destPath.string().c_str(), &destDb);
    if (rc != SQLITE_OK) {
        std::string err = destDb ? sqlite3_errmsg(destDb) : "Failed to allocate sqlite db handle";
        if (destDb) {
            sqlite3_close(destDb);
        }
        throw DatabaseError("Failed to open backup destination " + destPath.string() + ": " + err);
    }

    sqlite3_backup* backup = sqlite3_backup_init(destDb, "main", db_, "main");
    if (!backup) {
        std::string err = sqlite3_errmsg(destDb);
        sqlite3_close(destDb);
        throw DatabaseError("Failed to start backup to " + destPath.string() + ": " + err);
    }

    // -1 copies every remaining page in one pass. For a desktop-scale
    // local database this is fast enough not to need the incremental
    // step/sleep/retry loop a server backup would use.
    sqlite3_backup_step(backup, -1);
    const int finishRc = sqlite3_backup_finish(backup);
    const std::string finishErr = finishRc != SQLITE_OK ? sqlite3_errmsg(destDb) : std::string();
    sqlite3_close(destDb);

    if (finishRc != SQLITE_OK) {
        throw DatabaseError("Backup to " + destPath.string() + " did not complete cleanly: " + finishErr);
    }
}

void DatabaseManager::restoreFrom(const std::filesystem::path& sourcePath) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!std::filesystem::exists(sourcePath)) {
        throw DatabaseError("Backup file does not exist: " + sourcePath.string());
    }

    sqlite3* sourceDb = nullptr;
    // SQLITE_OPEN_READONLY: a restore should never be able to write back
    // into the backup file it's restoring from.
    int rc = sqlite3_open_v2(sourcePath.string().c_str(), &sourceDb, SQLITE_OPEN_READONLY, nullptr);
    if (rc != SQLITE_OK) {
        std::string err = sourceDb ? sqlite3_errmsg(sourceDb) : "Failed to allocate sqlite db handle";
        if (sourceDb) {
            sqlite3_close(sourceDb);
        }
        throw DatabaseError("Failed to open backup file " + sourcePath.string() + ": " + err);
    }

    // Source and destination are swapped relative to backupTo(): here
    // db_ (the live, already-open connection) is the destination being
    // overwritten from the backup file.
    sqlite3_backup* backup = sqlite3_backup_init(db_, "main", sourceDb, "main");
    if (!backup) {
        std::string err = sqlite3_errmsg(db_);
        sqlite3_close(sourceDb);
        throw DatabaseError("Failed to start restore from " + sourcePath.string() + ": " + err);
    }

    sqlite3_backup_step(backup, -1);
    const int finishRc = sqlite3_backup_finish(backup);
    const std::string finishErr = finishRc != SQLITE_OK ? sqlite3_errmsg(db_) : std::string();
    sqlite3_close(sourceDb);

    if (finishRc != SQLITE_OK) {
        throw DatabaseError("Restore from " + sourcePath.string() + " did not complete cleanly: " + finishErr);
    }
}

} // namespace nexus::core::database
