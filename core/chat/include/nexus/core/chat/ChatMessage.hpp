#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nexus::core::chat {

/// A single message within a conversation. `role` is "user" or "assistant"
/// (a plain string rather than an enum since a later phase may add
/// "system"/"tool" roles without breaking storage).
struct ChatMessage {
    std::string id;
    std::string conversationId;
    std::string role;
    std::string content;
    std::vector<std::string> attachmentPaths;
    std::int64_t createdAtEpochMs = 0;
};

/// A conversation's metadata (messages live separately in
/// ConversationStore, keyed by conversation id).
struct Conversation {
    std::string id;
    std::string title;
    bool pinned = false;
    std::int64_t createdAtEpochMs = 0;
    std::int64_t updatedAtEpochMs = 0;
};

} // namespace nexus::core::chat
