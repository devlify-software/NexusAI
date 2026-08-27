#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <thread>
#include "nexus/core/chat/ConversationStore.hpp"
#include "nexus/core/database/DatabaseManager.hpp"
#include "nexus/core/database/BackupManager.hpp"

class DatabaseTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        testDbPath_ = std::filesystem::temp_directory_path() / ("nexus_test_" + suffix + ".db");
        backupDir_ = std::filesystem::temp_directory_path() / ("nexus_test_backups_" + suffix);
        if (std::filesystem::exists(testDbPath_)) {
            std::filesystem::remove(testDbPath_);
        }
    }

    void TearDown() override {
        if (std::filesystem::exists(testDbPath_)) {
            std::filesystem::remove(testDbPath_);
        }
        std::error_code ec;
        std::filesystem::remove_all(backupDir_, ec);
    }

    std::filesystem::path testDbPath_;
    std::filesystem::path backupDir_;
};

TEST_F(DatabaseTest, DatabaseManagerCreatesFileAndMigratesSchema) {
    {
        nexus::core::database::DatabaseManager db(testDbPath_);
        EXPECT_EQ(db.schemaVersion(), 0);
        db.migrate(1);
        EXPECT_EQ(db.schemaVersion(), 1);
    }
    EXPECT_TRUE(std::filesystem::exists(testDbPath_));
}

TEST_F(DatabaseTest, ConversationStorePersistsAndReloadsFromDatabase) {
    auto db = std::make_shared<nexus::core::database::DatabaseManager>(testDbPath_);
    
    {
        nexus::core::chat::ConversationStore store(db);
        auto conv = store.createConversation("Persistent Test Chat");
        store.setPinned(conv.id, true);
        store.addMessage(conv.id, "user", "Hello SQLite", {"/path/to/doc.pdf"});
        store.addMessage(conv.id, "assistant", "Hello User!");
    }

    // Re-open store with same DB to test persistence reload
    {
        nexus::core::chat::ConversationStore store(db);
        auto convs = store.listConversations();
        ASSERT_EQ(convs.size(), 1);
        EXPECT_EQ(convs[0].title, "Persistent Test Chat");
        EXPECT_TRUE(convs[0].pinned);

        auto msgs = store.messages(convs[0].id);
        ASSERT_EQ(msgs.size(), 2);
        EXPECT_EQ(msgs[0].role, "user");
        EXPECT_EQ(msgs[0].content, "Hello SQLite");
        ASSERT_EQ(msgs[0].attachmentPaths.size(), 1);
        EXPECT_EQ(msgs[0].attachmentPaths[0], "/path/to/doc.pdf");
        EXPECT_EQ(msgs[1].role, "assistant");
        EXPECT_EQ(msgs[1].content, "Hello User!");
    }
}

TEST_F(DatabaseTest, BackupToThenRestoreFromRoundTripsData) {
    auto db = std::make_shared<nexus::core::database::DatabaseManager>(testDbPath_);
    db->migrate(1);

    {
        nexus::core::chat::ConversationStore store(db);
        store.createConversation("Before Backup");
    }

    const auto backupPath = backupDir_ / "manual.db";
    db->backupTo(backupPath);
    ASSERT_TRUE(std::filesystem::exists(backupPath));

    // Diverge the live database from what was backed up.
    {
        nexus::core::chat::ConversationStore store(db);
        store.createConversation("After Backup");
        ASSERT_EQ(store.listConversations().size(), 2);
    }

    db->restoreFrom(backupPath);

    // The restored DatabaseManager connection is the same live handle, but
    // ConversationStore caches its own copy loaded at construction time —
    // exactly the staleness restoreFrom()'s doc comment warns about — so a
    // fresh store instance is required to see the restored state, mirroring
    // what a real restart does.
    nexus::core::chat::ConversationStore restoredStore(db);
    auto convs = restoredStore.listConversations();
    ASSERT_EQ(convs.size(), 1);
    EXPECT_EQ(convs[0].title, "Before Backup");
}

TEST_F(DatabaseTest, BackupManagerRunBackupNowCreatesRetrievableSnapshot) {
    auto db = std::make_shared<nexus::core::database::DatabaseManager>(testDbPath_);
    db->migrate(1);

    nexus::core::database::BackupManager backupManager(db, backupDir_, /*retainCount=*/7);
    auto record = backupManager.runBackupNow();

    EXPECT_TRUE(std::filesystem::exists(record.path));
    EXPECT_GT(record.sizeBytes, 0u);

    auto listed = backupManager.listBackups();
    ASSERT_EQ(listed.size(), 1u);
    EXPECT_EQ(listed[0].path, record.path);
}

TEST_F(DatabaseTest, BackupManagerRestoreFromBackupWritesSafetyBackupFirst) {
    auto db = std::make_shared<nexus::core::database::DatabaseManager>(testDbPath_);
    db->migrate(1);

    nexus::core::database::BackupManager backupManager(db, backupDir_, /*retainCount=*/7);

    {
        nexus::core::chat::ConversationStore store(db);
        store.createConversation("Original");
    }
    auto snapshot = backupManager.runBackupNow();

    {
        nexus::core::chat::ConversationStore store(db);
        store.createConversation("Accidental Change");
    }

    backupManager.restoreFromBackup(snapshot);

    // restoreFromBackup() should have taken its own "pre-restore" safety
    // backup before overwriting, so there are now 2 backups on disk: the
    // original snapshot plus the pre-restore one.
    EXPECT_EQ(backupManager.listBackups().size(), 2u);

    nexus::core::chat::ConversationStore restoredStore(db);
    auto convs = restoredStore.listConversations();
    ASSERT_EQ(convs.size(), 1);
    EXPECT_EQ(convs[0].title, "Original");
}

TEST_F(DatabaseTest, BackupManagerPrunesBeyondRetainCount) {
    auto db = std::make_shared<nexus::core::database::DatabaseManager>(testDbPath_);
    db->migrate(1);

    nexus::core::database::BackupManager backupManager(db, backupDir_, /*retainCount=*/3);
    for (int i = 0; i < 5; ++i) {
        backupManager.runBackupNow();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    EXPECT_EQ(backupManager.listBackups().size(), 3u);
}
