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

TEST(SchedulerTest, ScheduleAtRunsAroundAbsoluteTime) {
    nexus::core::scheduler::TaskScheduler scheduler;
    std::atomic<bool> executed{false};

    const auto when = std::chrono::system_clock::now() + std::chrono::milliseconds(50);
    scheduler.scheduleAt("reminder_task", "Reminder", when, [&]() { executed = true; });

    EXPECT_TRUE(scheduler.hasTask("reminder_task"));
    EXPECT_FALSE(executed.load());

    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    EXPECT_TRUE(executed.load());
    EXPECT_FALSE(scheduler.hasTask("reminder_task"));
}

TEST(SchedulerTest, ScheduleAtInThePastRunsImmediately) {
    nexus::core::scheduler::TaskScheduler scheduler;
    std::atomic<bool> executed{false};

    const auto when = std::chrono::system_clock::now() - std::chrono::seconds(30);
    scheduler.scheduleAt("overdue_task", "Overdue", when, [&]() { executed = true; });

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_TRUE(executed.load());
}
