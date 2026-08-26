#include "nexus/core/events/EventBus.hpp"

namespace nexus::core::events {

// Standard core system events
struct SystemStateChangedEvent {
    std::string stateName;
    std::string newValue;
};

struct ConversationUpdatedEvent {
    std::string conversationId;
    std::string action; // "created", "updated", "deleted"
};

} // namespace nexus::core::events
