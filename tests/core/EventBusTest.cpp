#include <gtest/gtest.h>
#include "nexus/core/events/EventBus.hpp"
#include <string>
#include <vector>

struct TestUserEvent {
    std::string username;
    int actionId;
};

struct TestSystemEvent {
    std::string code;
};

TEST(EventBusTest, SubscribeAndPublishFiresCallback) {
    nexus::core::events::EventBus bus;
    
    std::string lastUser;
    int lastAction = 0;

    auto subId = bus.subscribe<TestUserEvent>([&](const TestUserEvent& e) {
        lastUser = e.username;
        lastAction = e.actionId;
    });

    EXPECT_EQ(bus.subscriberCount(), 1);

    bus.publish(TestUserEvent{"Alice", 42});

    EXPECT_EQ(lastUser, "Alice");
    EXPECT_EQ(lastAction, 42);

    // Unsubscribe
    EXPECT_TRUE(bus.unsubscribe(subId));
    EXPECT_EQ(bus.subscriberCount(), 0);

    bus.publish(TestUserEvent{"Bob", 99});
    // Should retain old values since callback unsubscribed
    EXPECT_EQ(lastUser, "Alice");
    EXPECT_EQ(lastAction, 42);
}

TEST(EventBusTest, MultipleSubscribersDifferentTypes) {
    nexus::core::events::EventBus bus;

    int userFiredCount = 0;
    int systemFiredCount = 0;

    bus.subscribe<TestUserEvent>([&](const TestUserEvent&) { userFiredCount++; });
    bus.subscribe<TestUserEvent>([&](const TestUserEvent&) { userFiredCount++; });
    bus.subscribe<TestSystemEvent>([&](const TestSystemEvent&) { systemFiredCount++; });

    EXPECT_EQ(bus.subscriberCount(), 3);

    bus.publish(TestUserEvent{"User1", 1});
    EXPECT_EQ(userFiredCount, 2);
    EXPECT_EQ(systemFiredCount, 0);

    bus.publish(TestSystemEvent{"ERR_01"});
    EXPECT_EQ(userFiredCount, 2);
    EXPECT_EQ(systemFiredCount, 1);
}
