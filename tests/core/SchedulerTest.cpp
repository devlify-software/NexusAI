#include <gtest/gtest.h>
#include "nexus/core/scheduler/TaskScheduler.hpp"

#include <atomic>
#include <chrono>
#include <thread>

TEST(SchedulerTest, SchedulesAndExecutesTask) {
    nexus::core::scheduler::TaskScheduler scheduler;
    std::atomic<bool> executed{false};

    scheduler.scheduleTask("test_task", "Test Task", std::chrono::milliseconds(50), false, [&]() {
        executed = true;
    });

    EXPECT_TRUE(scheduler.hasTask("test_task"));

    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    EXPECT_TRUE(executed.load());
    EXPECT_FALSE(scheduler.hasTask("test_task"));
}
