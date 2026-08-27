#pragma once

#include <any>
#include <functional>
#include <mutex>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include <cstdint>
#include <memory>
#include <utility>

namespace nexus::core::events {

using SubscriptionId = std::uint64_t;

/// Thread-safe type-indexed EventBus enabling decoupled publish-subscribe
/// communication across NexusAI subsystems.
class EventBus final {
public:
    EventBus() = default;
    ~EventBus() = default;

    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;

    /// Subscribe a callback to events of type `EventType`.
    /// Returns a SubscriptionId that can be used to unsubscribe later.
    template <typename EventType>
    SubscriptionId subscribe(std::function<void(const EventType&)> callback) {
        std::scoped_lock lock(mutex_);
        const auto id = ++nextSubscriptionId_;
        const auto typeIdx = std::type_index(typeid(EventType));

        auto wrapper = [cb = std::move(callback)](const std::any& eventData) {
            cb(std::any_cast<const EventType&>(eventData));
        };

        subscribers_[typeIdx].push_back(SubscriberEntry{id, std::move(wrapper)});
        subscriptionTypeMap_.emplace(id, typeIdx);
        return id;
    }

    /// Unsubscribe a previously registered subscription by ID.
    bool unsubscribe(SubscriptionId id) {
        std::scoped_lock lock(mutex_);
        auto itMap = subscriptionTypeMap_.find(id);
        if (itMap == subscriptionTypeMap_.end()) {
            return false;
        }

        const auto typeIdx = itMap->second;
        subscriptionTypeMap_.erase(itMap);

        auto itSub = subscribers_.find(typeIdx);
        if (itSub != subscribers_.end()) {
            auto& vec = itSub->second;
            std::erase_if(vec, [id](const SubscriberEntry& entry) { return entry.id == id; });
            if (vec.empty()) {
                subscribers_.erase(itSub);
            }
        }
        return true;
    }

    /// Publish an event to all subscribers registered for `EventType`.
    template <typename EventType>
    void publish(const EventType& event) {
        std::vector<std::function<void(const std::any&)>> callbacks;
        {
            std::scoped_lock lock(mutex_);
            const auto typeIdx = std::type_index(typeid(EventType));
            auto it = subscribers_.find(typeIdx);
            if (it != subscribers_.end()) {
                callbacks.reserve(it->second.size());
                for (const auto& entry : it->second) {
                    callbacks.push_back(entry.callback);
                }
            }
        }

        // Invoke callbacks outside mutex lock to prevent deadlocks if a subscriber publishes or unsubscribes
        const std::any eventAny = event;
        for (const auto& cb : callbacks) {
            cb(eventAny);
        }
    }

    /// Returns total active subscriber count across all event types.
    std::size_t subscriberCount() const {
        std::scoped_lock lock(mutex_);
        return subscriptionTypeMap_.size();
    }

private:
    struct SubscriberEntry {
        SubscriptionId id;
        std::function<void(const std::any&)> callback;
    };

    mutable std::mutex mutex_;
    SubscriptionId nextSubscriptionId_ = 0;
    std::unordered_map<std::type_index, std::vector<SubscriberEntry>> subscribers_;
    std::unordered_map<SubscriptionId, std::type_index> subscriptionTypeMap_;
};

} // namespace nexus::core::events
