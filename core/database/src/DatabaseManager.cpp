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
}

} // namespace nexus::core::database
