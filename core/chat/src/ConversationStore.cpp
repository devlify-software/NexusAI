#include "nexus/core/chat/ConversationStore.hpp"
#include "nexus/core/database/DatabaseManager.hpp"
#include <nlohmann/json.hpp>
#include <sqlite3.h>

namespace nexus::core::chat {

using json = nlohmann::json;

namespace {
std::string toLower(std::string_view s) {
    std::string result(s);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}
} // namespace

ConversationStore::ConversationStore(std::shared_ptr<database::DatabaseManager> db) : db_(std::move(db)) {
    if (db_) {
        db_->migrate(1);
        loadFromDatabase();
    }
}

void ConversationStore::loadFromDatabase() {
    if (!db_ || !db_->handle()) return;

    // Load conversations
    const char* convSql = "SELECT id, title, pinned, created_at, updated_at FROM conversations ORDER BY created_at ASC;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_->handle(), convSql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Conversation c;
            c.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            c.title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            c.pinned = sqlite3_column_int(stmt, 2) != 0;
            c.createdAtEpochMs = sqlite3_column_int64(stmt, 3);
            c.updatedAtEpochMs = sqlite3_column_int64(stmt, 4);

            conversations_.push_back(c);
            messagesByConversation_[c.id] = {};

            // track seq numbers
            if (c.id.rfind("conv-", 0) == 0) {
                try {
                    int seq = std::stoi(c.id.substr(5));
                    nextConversationSeq_ = std::max(nextConversationSeq_, seq + 1);
                } catch (...) {}
            }
        }
        sqlite3_finalize(stmt);
    }

    // Load messages
    const char* msgSql = "SELECT id, conversation_id, role, content, timestamp, attachments_json FROM messages ORDER BY timestamp ASC;";
    if (sqlite3_prepare_v2(db_->handle(), msgSql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            ChatMessage m;
            m.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            m.conversationId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            m.role = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            m.content = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            m.createdAtEpochMs = sqlite3_column_int64(stmt, 4);

            const char* attachJson = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
            if (attachJson) {
                try {
                    auto j = json::parse(attachJson);
                    if (j.is_array()) {
                        m.attachmentPaths = j.get<std::vector<std::string>>();
                    }
                } catch (...) {}
            }

            messagesByConversation_[m.conversationId].push_back(m);

            if (m.id.rfind("msg-", 0) == 0) {
                try {
                    int seq = std::stoi(m.id.substr(4));
                    nextMessageSeq_ = std::max(nextMessageSeq_, seq + 1);
                } catch (...) {}
            }
        }
        sqlite3_finalize(stmt);
    }
}

std::int64_t ConversationStore::nowEpochMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
              std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::string ConversationStore::nextConversationId() {
    return "conv-" + std::to_string(nextConversationSeq_++);
}

std::string ConversationStore::nextMessageId() {
    return "msg-" + std::to_string(nextMessageSeq_++);
}

Conversation ConversationStore::createConversation(std::string title) {
    std::scoped_lock lock(mutex_);
    Conversation conversation;
    conversation.id = nextConversationId();
    conversation.title = std::move(title);
    conversation.createdAtEpochMs = nowEpochMs();
    conversation.updatedAtEpochMs = conversation.createdAtEpochMs;

    conversations_.push_back(conversation);
    messagesByConversation_[conversation.id] = {};

    if (db_ && db_->handle()) {
        const char* sql = "INSERT INTO conversations (id, title, pinned, created_at, updated_at) VALUES (?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, conversation.id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, conversation.title.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 3, conversation.pinned ? 1 : 0);
            sqlite3_bind_int64(stmt, 4, conversation.createdAtEpochMs);
            sqlite3_bind_int64(stmt, 5, conversation.updatedAtEpochMs);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }

    return conversation;
}

void ConversationStore::renameConversation(const std::string& id, std::string newTitle) {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(conversations_.begin(), conversations_.end(),
                           [&](const Conversation& c) { return c.id == id; });
    if (it == conversations_.end()) {
        throw ConversationNotFoundError(id);
    }
    it->title = std::move(newTitle);
    it->updatedAtEpochMs = nowEpochMs();

    if (db_ && db_->handle()) {
        const char* sql = "UPDATE conversations SET title = ?, updated_at = ? WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, it->title.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 2, it->updatedAtEpochMs);
            sqlite3_bind_text(stmt, 3, id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

void ConversationStore::deleteConversation(const std::string& id) {
    std::scoped_lock lock(mutex_);
    const auto originalSize = conversations_.size();
    std::erase_if(conversations_, [&](const Conversation& c) { return c.id == id; });
    if (conversations_.size() == originalSize) {
        throw ConversationNotFoundError(id);
    }
    messagesByConversation_.erase(id);

    if (db_ && db_->handle()) {
        const char* sql = "DELETE FROM conversations WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

void ConversationStore::setPinned(const std::string& id, bool pinned) {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(conversations_.begin(), conversations_.end(),
                           [&](const Conversation& c) { return c.id == id; });
    if (it == conversations_.end()) {
        throw ConversationNotFoundError(id);
    }
    it->pinned = pinned;
    it->updatedAtEpochMs = nowEpochMs();

    if (db_ && db_->handle()) {
        const char* sql = "UPDATE conversations SET pinned = ?, updated_at = ? WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, pinned ? 1 : 0);
            sqlite3_bind_int64(stmt, 2, it->updatedAtEpochMs);
            sqlite3_bind_text(stmt, 3, id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

std::optional<Conversation> ConversationStore::findConversation(const std::string& id) const {
    std::scoped_lock lock(mutex_);
    auto it = std::find_if(conversations_.begin(), conversations_.end(),
                           [&](const Conversation& c) { return c.id == id; });
    if (it == conversations_.end()) {
        return std::nullopt;
    }
    return *it;
}

std::vector<Conversation> ConversationStore::listConversations() const {
    std::scoped_lock lock(mutex_);
    std::vector<Conversation> result = conversations_;
    std::sort(result.begin(), result.end(), [](const Conversation& a, const Conversation& b) {
        if (a.pinned != b.pinned) {
            return a.pinned; // pinned first
        }
        return a.updatedAtEpochMs > b.updatedAtEpochMs; // most recent first
    });
    return result;
}

std::vector<Conversation> ConversationStore::search(std::string_view query) const {
    std::scoped_lock lock(mutex_);
    const auto needle = toLower(query);
    std::vector<Conversation> result;
    for (const auto& conversation : conversations_) {
        if (needle.empty() || toLower(conversation.title).find(needle) != std::string::npos) {
            result.push_back(conversation);
        }
    }
    std::sort(result.begin(), result.end(), [](const Conversation& a, const Conversation& b) {
        if (a.pinned != b.pinned) {
            return a.pinned;
        }
        return a.updatedAtEpochMs > b.updatedAtEpochMs;
    });
    return result;
}

ChatMessage ConversationStore::addMessage(const std::string& conversationId, std::string role,
                                          std::string content,
                                          std::vector<std::string> attachmentPaths) {
    std::scoped_lock lock(mutex_);
    auto convIt = std::find_if(conversations_.begin(), conversations_.end(),
                               [&](const Conversation& c) { return c.id == conversationId; });
    if (convIt == conversations_.end()) {
        throw ConversationNotFoundError(conversationId);
    }

    ChatMessage message;
    message.id = nextMessageId();
    message.conversationId = conversationId;
    message.role = std::move(role);
    message.content = std::move(content);
    message.attachmentPaths = std::move(attachmentPaths);
    message.createdAtEpochMs = nowEpochMs();

    messagesByConversation_[conversationId].push_back(message);
    convIt->updatedAtEpochMs = message.createdAtEpochMs;

    if (db_ && db_->handle()) {
        const char* msgSql = "INSERT INTO messages (id, conversation_id, role, content, timestamp, attachments_json) VALUES (?, ?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), msgSql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, message.id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, message.conversationId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, message.role.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, message.content.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 5, message.createdAtEpochMs);
            std::string attachJson = json(message.attachmentPaths).dump();
            sqlite3_bind_text(stmt, 6, attachJson.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }

        const char* convSql = "UPDATE conversations SET updated_at = ? WHERE id = ?;";
        if (sqlite3_prepare_v2(db_->handle(), convSql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int64(stmt, 1, convIt->updatedAtEpochMs);
            sqlite3_bind_text(stmt, 2, conversationId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }

    return message;
}

std::vector<ChatMessage> ConversationStore::messages(const std::string& conversationId) const {
    std::scoped_lock lock(mutex_);
    auto it = messagesByConversation_.find(conversationId);
    if (it == messagesByConversation_.end()) {
        throw ConversationNotFoundError(conversationId);
    }
    return it->second;
}

void ConversationStore::replaceLastMessage(const std::string& conversationId, std::string role,
                                           std::string content) {
    std::scoped_lock lock(mutex_);
    auto it = messagesByConversation_.find(conversationId);
    if (it == messagesByConversation_.end() || it->second.empty()) {
        throw ConversationNotFoundError(conversationId);
    }
    auto& lastMessage = it->second.back();
    lastMessage.role = std::move(role);
    lastMessage.content = std::move(content);
    lastMessage.createdAtEpochMs = nowEpochMs();

    if (db_ && db_->handle()) {
        const char* msgSql = "UPDATE messages SET role = ?, content = ?, timestamp = ? WHERE id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_->handle(), msgSql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, lastMessage.role.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, lastMessage.content.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 3, lastMessage.createdAtEpochMs);
            sqlite3_bind_text(stmt, 4, lastMessage.id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);
        }
    }
}

std::string ConversationStore::exportConversationToJson(const std::string& id) const {
    std::scoped_lock lock(mutex_);
    auto convIt = std::find_if(conversations_.begin(), conversations_.end(),
                               [&](const Conversation& c) { return c.id == id; });
    if (convIt == conversations_.end()) {
        throw ConversationNotFoundError(id);
    }

    json messagesJson = json::array();
    for (const auto& message : messagesByConversation_.at(id)) {
        messagesJson.push_back(json{
            {"role", message.role},
            {"content", message.content},
            {"attachments", message.attachmentPaths},
            {"createdAtEpochMs", message.createdAtEpochMs},
        });
    }

    const json document{
        {"schemaVersion", 1},
        {"title", convIt->title},
        {"pinned", convIt->pinned},
        {"messages", messagesJson},
    };

    return document.dump(2);
}

Conversation ConversationStore::importConversationFromJson(const std::string& jsonText) {
    json document;
    try {
        document = json::parse(jsonText);
    } catch (const json::parse_error& ex) {
        throw ConversationImportError(std::string("Malformed conversation JSON: ") + ex.what());
    }

    if (!document.contains("title") || !document.contains("messages")) {
        throw ConversationImportError("Conversation JSON missing 'title' or 'messages'");
    }
    if (!document.at("messages").is_array()) {
        throw ConversationImportError("Conversation JSON 'messages' must be an array");
    }

    Conversation conversation = createConversation(document.at("title").get<std::string>());
    if (document.value("pinned", false)) {
        setPinned(conversation.id, true);
        conversation.pinned = true;
    }

    for (const auto& messageJson : document.at("messages")) {
        if (!messageJson.contains("role") || !messageJson.contains("content")) {
            throw ConversationImportError("Each message must have 'role' and 'content'");
        }
        std::vector<std::string> attachments;
        if (messageJson.contains("attachments") && messageJson.at("attachments").is_array()) {
            attachments = messageJson.at("attachments").get<std::vector<std::string>>();
        }
        addMessage(conversation.id, messageJson.at("role").get<std::string>(),
                  messageJson.at("content").get<std::string>(), std::move(attachments));
    }

    return conversation;
}

} // namespace nexus::core::chat
