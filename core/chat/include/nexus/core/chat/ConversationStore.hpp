#pragma once

#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "nexus/core/chat/ChatMessage.hpp"

namespace nexus::core::database {
class DatabaseManager;
}

namespace nexus::core::chat {

/// Thrown when an operation references a conversation id that doesn't exist.
class ConversationNotFoundError final : public std::out_of_range {
public:
    explicit ConversationNotFoundError(const std::string& id)
        : std::out_of_range("No conversation with id: " + id) {}
};

/// Thrown by importConversationFromJson() on malformed input.
class ConversationImportError final : public std::runtime_error {
public:
    explicit ConversationImportError(const std::string& message) : std::runtime_error(message) {}
};

/// Thread-safe, in-memory store of conversations and their messages.
///
/// Deliberately in-memory only for this slice — durable persistence
/// belongs to the database layer (`core/database`, not yet built), so
/// conversations do not currently survive an application restart. This is
/// a real limitation, not a placeholder: everything else (CRUD, search,
/// export/import) is fully functional against this in-memory store.
///
/// IDs are simple incrementing "conv-N"/"msg-N" strings, not UUIDs — a
/// proper UUID generator is a `core/utils` concern for a later phase.
class ConversationStore final {
public:
    ConversationStore() = default;
    explicit ConversationStore(std::shared_ptr<nexus::core::database::DatabaseManager> db);

    Conversation createConversation(std::string title);
    void renameConversation(const std::string& id, std::string newTitle);
    void deleteConversation(const std::string& id);
    void setPinned(const std::string& id, bool pinned);

    [[nodiscard]] std::optional<Conversation> findConversation(const std::string& id) const;

    /// Pinned conversations first (in pin order), then unpinned ones,
    /// each group ordered by most-recently-updated first.
    [[nodiscard]] std::vector<Conversation> listConversations() const;

    /// Case-insensitive substring match against conversation titles.
    [[nodiscard]] std::vector<Conversation> search(std::string_view query) const;

    ChatMessage addMessage(const std::string& conversationId, std::string role,
                           std::string content, std::vector<std::string> attachmentPaths = {});

    [[nodiscard]] std::vector<ChatMessage> messages(const std::string& conversationId) const;

    /// Replaces the most recent message in the conversation (used by
    /// "Regenerate" — replaces the last assistant reply without disturbing
    /// the user message that prompted it).
    /// @throws ConversationNotFoundError if there are no messages to replace.
    void replaceLastMessage(const std::string& conversationId, std::string role,
                            std::string content);

    /// Serializes a conversation and all its messages to a JSON string.
    /// @throws ConversationNotFoundError if `id` doesn't exist.
    [[nodiscard]] std::string exportConversationToJson(const std::string& id) const;

    /// Parses JSON produced by exportConversationToJson() and creates a
    /// *new* conversation (with a freshly assigned id) populated with the
    /// imported messages. Returns the new conversation.
    /// @throws ConversationImportError on malformed input.
    Conversation importConversationFromJson(const std::string& json);

private:
    void loadFromDatabase();
    [[nodiscard]] std::string nextConversationId();
    [[nodiscard]] std::string nextMessageId();
    [[nodiscard]] static std::int64_t nowEpochMs();

    mutable std::mutex mutex_;
    std::shared_ptr<nexus::core::database::DatabaseManager> db_;
    std::vector<Conversation> conversations_;
    std::unordered_map<std::string, std::vector<ChatMessage>> messagesByConversation_;
    int nextConversationSeq_ = 1;
    int nextMessageSeq_ = 1;
};

} // namespace nexus::core::chat
