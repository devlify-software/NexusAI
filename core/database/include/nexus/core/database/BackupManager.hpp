#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <vector>

namespace nexus::core::database {

class DatabaseManager;

/// A single backup snapshot on disk.
struct BackupRecord {
    std::filesystem::path path;
    std::int64_t createdAtEpochMs = 0;
    std::uintmax_t sizeBytes = 0;
};

/// Writes timestamped copies of the live database into a backup directory
/// and prunes old ones beyond a retention count. Doesn't schedule itself —
/// call runBackupNow() directly (e.g. from a menu action) or wire it to
/// TaskScheduler for automatic periodic backups; see Application::bootstrap
/// for the recurring-daily wiring used by the app.
class BackupManager final {
public:
    /// `backupDirectory` is created if it doesn't exist. `retainCount` is
    /// how many of the most recent backups to keep — older ones are
    /// deleted after each successful backup. A `retainCount` of 0 means
    /// unlimited (nothing is ever pruned).
    BackupManager(std::shared_ptr<DatabaseManager> db, std::filesystem::path backupDirectory,
                 int retainCount = 7);

    /// Writes a new timestamped backup, prunes anything beyond
    /// `retainCount`, and returns the record for the backup just written.
    /// @throws DatabaseError (propagated from DatabaseManager::backupTo)
    /// if the backup itself fails.
    BackupRecord runBackupNow();

    /// Restores the live database from `backup.path`. For safety, this
    /// first writes a fresh "pre-restore" backup of whatever is currently
    /// live (so restoring is never a one-way trip if it turns out to be a
    /// mistake), then overwrites the live database with `backup`'s
    /// contents. As with DatabaseManager::restoreFrom, the in-memory
    /// stores built on top of the database don't know their cached data
    /// just changed underneath them — the caller must prompt the user to
    /// restart the application before treating the restore as complete.
    /// @throws DatabaseError if either backup step fails.
    void restoreFromBackup(const BackupRecord& backup);

    /// Existing backups in `backupDirectory`, most recent first. Rescans
    /// the directory on every call so it reflects backups made outside
    /// this process too.
    [[nodiscard]] std::vector<BackupRecord> listBackups() const;

    [[nodiscard]] const std::filesystem::path& backupDirectory() const { return backupDirectory_; }

private:
    void pruneOldBackups() const;

    std::shared_ptr<DatabaseManager> db_;
    std::filesystem::path backupDirectory_;
    int retainCount_;
    mutable std::mutex mutex_;
};

} // namespace nexus::core::database
