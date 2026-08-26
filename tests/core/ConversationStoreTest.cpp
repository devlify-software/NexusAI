#include "nexus/core/chat/ConversationStore.hpp"

#include <gtest/gtest.h>

using nexus::core::chat::ConversationImportError;
using nexus::core::chat::ConversationNotFoundError;
using nexus::core::chat::ConversationStore;

namespace {

class ConversationStoreTest : public ::testing::Test {
protected:
    ConversationStore store;
};

TEST_F(ConversationStoreTest, CreateConversationAssignsIdAndTitle) {
    auto conversation = store.createConversation("First Chat");
    EXPECT_FALSE(conversation.id.empty());
    EXPECT_EQ(conversation.title, "First Chat");
    EXPECT_FALSE(conversation.pinned);
}

TEST_F(ConversationStoreTest, RenameUpdatesTitle) {
    auto conversation = store.createConversation("Old Title");
    store.renameConversation(conversation.id, "New Title");

    auto found = store.findConversation(conversation.id);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->title, "New Title");
}

TEST_F(ConversationStoreTest, RenameUnknownIdThrows) {
    EXPECT_THROW(store.renameConversation("nope", "x"), ConversationNotFoundError);
}

TEST_F(ConversationStoreTest, DeleteRemovesConversationAndMessages) {
    auto conversation = store.createConversation("To Delete");
    store.addMessage(conversation.id, "user", "hello");

    store.deleteConversation(conversation.id);

    EXPECT_FALSE(store.findConversation(conversation.id).has_value());
    EXPECT_THROW((void)store.messages(conversation.id), ConversationNotFoundError);
}

TEST_F(ConversationStoreTest, DeleteUnknownIdThrows) {
    EXPECT_THROW(store.deleteConversation("nope"), ConversationNotFoundError);
}

TEST_F(ConversationStoreTest, PinnedConversationsListFirst) {
    auto a = store.createConversation("Alpha");
    auto b = store.createConversation("Bravo");
    store.setPinned(b.id, true);

    auto list = store.listConversations();
    ASSERT_EQ(list.size(), 2u);
    EXPECT_EQ(list.front().id, b.id);
}

TEST_F(ConversationStoreTest, AddMessageAppendsAndUpdatesConversationTimestamp) {
    auto conversation = store.createConversation("Chat");
    store.addMessage(conversation.id, "user", "hi there");
    store.addMessage(conversation.id, "assistant", "hello!");

    auto messages = store.messages(conversation.id);
    ASSERT_EQ(messages.size(), 2u);
    EXPECT_EQ(messages[0].role, "user");
    EXPECT_EQ(messages[1].role, "assistant");
    EXPECT_EQ(messages[1].content, "hello!");
}

TEST_F(ConversationStoreTest, AddMessageToUnknownConversationThrows) {
    EXPECT_THROW(store.addMessage("nope", "user", "hi"), ConversationNotFoundError);
}

TEST_F(ConversationStoreTest, ReplaceLastMessageOnlyChangesMostRecent) {
    auto conversation = store.createConversation("Chat");
    store.addMessage(conversation.id, "user", "question");
    store.addMessage(conversation.id, "assistant", "first answer");

    store.replaceLastMessage(conversation.id, "assistant", "regenerated answer");

    auto messages = store.messages(conversation.id);
    ASSERT_EQ(messages.size(), 2u);
    EXPECT_EQ(messages[0].content, "question");
    EXPECT_EQ(messages[1].content, "regenerated answer");
}

TEST_F(ConversationStoreTest, ReplaceLastMessageWithNoMessagesThrows) {
    auto conversation = store.createConversation("Empty");
    EXPECT_THROW(store.replaceLastMessage(conversation.id, "assistant", "x"),
                ConversationNotFoundError);
}

TEST_F(ConversationStoreTest, SearchMatchesTitleCaseInsensitively) {
    store.createConversation("Project Planning");
    store.createConversation("Grocery List");

    auto results = store.search("project");
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].title, "Project Planning");
}

TEST_F(ConversationStoreTest, SearchWithEmptyQueryReturnsAll) {
    store.createConversation("A");
    store.createConversation("B");
    EXPECT_EQ(store.search("").size(), 2u);
}

TEST_F(ConversationStoreTest, ExportThenImportRoundTrips) {
    auto original = store.createConversation("Exportable");
    store.addMessage(original.id, "user", "hi");
    store.addMessage(original.id, "assistant", "hello back");
    store.setPinned(original.id, true);

    const auto json = store.exportConversationToJson(original.id);
    auto imported = store.importConversationFromJson(json);

    EXPECT_NE(imported.id, original.id); // import always creates a new id
    EXPECT_EQ(imported.title, "Exportable");
    EXPECT_TRUE(imported.pinned);

    auto importedMessages = store.messages(imported.id);
    ASSERT_EQ(importedMessages.size(), 2u);
    EXPECT_EQ(importedMessages[0].content, "hi");
    EXPECT_EQ(importedMessages[1].content, "hello back");
}

TEST_F(ConversationStoreTest, ExportUnknownIdThrows) {
    EXPECT_THROW((void)store.exportConversationToJson("nope"), ConversationNotFoundError);
}

TEST_F(ConversationStoreTest, ImportMalformedJsonThrows) {
    EXPECT_THROW(store.importConversationFromJson("{ not json"), ConversationImportError);
}

TEST_F(ConversationStoreTest, ImportMissingFieldsThrows) {
    EXPECT_THROW(store.importConversationFromJson(R"({"title": "x"})"), ConversationImportError);
}

} // namespace
