#include <gtest/gtest.h>

#include <filesystem>
#include "nexus/core/chat/ConversationStore.hpp"
#include "nexus/core/database/DatabaseManager.hpp"

class DatabaseTest : public ::testing::Test {
protected:
    void SetUp() override {
        testDbPath_ = std::filesystem::temp_directory_path() / ("nexus_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".db");
        if (std::filesystem::exists(testDbPath_)) {
            std::filesystem::remove(testDbPath_);
        }
    }

    void TearDown() override {
        if (std::filesystem::exists(testDbPath_)) {
            std::filesystem::remove(testDbPath_);
        }
    }

    std::filesystem::path testDbPath_;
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
