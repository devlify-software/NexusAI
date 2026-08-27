#include "nexus/core/database/BackupManager.hpp"
#include "nexus/core/database/DatabaseManager.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace nexus::core::database {

namespace {

std::int64_t nowEpochMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

/// "nexus-backup-20260826-153045.db" — human-readable and unique per
/// second. Ordering for pruning/listing is done by filesystem mtime, not
/// by parsing this name, so it doesn't need to sort lexicographically.
std::string timestampedFileName() {
    const auto now = std::chrono::system_clock::now();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    const std::time_t nowTimeT = std::chrono::system_clock::to_time_t(now);
    std::tm utcTm{};
#if defined(_WIN32)
    gmtime_s(&utcTm, &nowTimeT);
#else
    gmtime_r(&nowTimeT, &utcTm);
#endif
    std::ostringstream oss;
    oss << "nexus-backup-" << std::put_time(&utcTm, "%Y%m%d-%H%M%S")
        << "-" << std::setfill('0') << std::setw(3) << ms << ".db";
    return oss.str();
}

} // namespace

BackupManager::BackupManager(std::shared_ptr<DatabaseManager> db, std::filesystem::path backupDirectory,
                             int retainCount)
    : db_(std::move(db)), backupDirectory_(std::move(backupDirectory)), retainCount_(retainCount) {
    std::filesystem::create_directories(backupDirectory_);
}

BackupRecord BackupManager::runBackupNow() {
    std::scoped_lock lock(mutex_);

    const auto destPath = backupDirectory_ / timestampedFileName();
    db_->backupTo(destPath);

    BackupRecord record;
    record.path = destPath;
    record.createdAtEpochMs = nowEpochMs();
    record.sizeBytes = std::filesystem::exists(destPath) ? std::filesystem::file_size(destPath) : 0;

    pruneOldBackups();

    return record;
}

void BackupManager::restoreFromBackup(const BackupRecord& backup) {
    std::scoped_lock lock(mutex_);

    if (!std::filesystem::exists(backup.path)) {
        throw DatabaseError("Backup file no longer exists: " + backup.path.string());
    }

    // Safety net: capture the current live state before overwriting it,
    // using a name that sorts after the file we're restoring from and is
    // clearly labeled, so pruneOldBackups() treats it like any other
    // backup and it's easy to spot in the list if the restore itself
    // turns out to be the mistake.
    const auto preRestorePath = backupDirectory_ / ("pre-restore-" + timestampedFileName());
    db_->backupTo(preRestorePath);

    db_->restoreFrom(backup.path);

    pruneOldBackups();
}

std::vector<BackupRecord> BackupManager::listBackups() const {
    std::scoped_lock lock(mutex_);

    std::vector<BackupRecord> records;
    if (!std::filesystem::exists(backupDirectory_)) {
        return records;
    }

    for (const auto& entry : std::filesystem::directory_iterator(backupDirectory_)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".db") continue;

        BackupRecord record;
        record.path = entry.path();
        record.sizeBytes = entry.file_size();
        const auto fsTime = entry.last_write_time();
        const auto sysTime = std::chrono::clock_cast<std::chrono::system_clock>(fsTime);
        record.createdAtEpochMs =
            std::chrono::duration_cast<std::chrono::milliseconds>(sysTime.time_since_epoch()).count();
        records.push_back(record);
    }

    std::sort(records.begin(), records.end(), [](const BackupRecord& a, const BackupRecord& b) {
        return a.createdAtEpochMs > b.createdAtEpochMs;
    });
    return records;
}

void BackupManager::pruneOldBackups() const {
    if (retainCount_ <= 0) return; // 0 (or negative) means unlimited

    std::vector<std::filesystem::directory_entry> entries;
    for (const auto& entry : std::filesystem::directory_iterator(backupDirectory_)) {
        if (entry.is_regular_file() && entry.path().extension() == ".db") {
            entries.push_back(entry);
        }
    }

    // Sort by actual filesystem mtime rather than filename — filenames
    // aren't guaranteed to share a common prefix (e.g. pre-restore safety
    // backups are named differently from regular ones), so lexicographic
    // filename order isn't reliably chronological order once those are
    // mixed in.
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return a.last_write_time() < b.last_write_time();
    });

    if (static_cast<int>(entries.size()) <= retainCount_) return;

    const std::size_t excess = entries.size() - static_cast<std::size_t>(retainCount_);
    for (std::size_t i = 0; i < excess; ++i) {
        std::error_code ec;
        std::filesystem::remove(entries[i].path(), ec);
    }
}

} // namespace nexus::core::database
