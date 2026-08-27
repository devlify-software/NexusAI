#include "nexus/core/reminders/ReminderStore.hpp"

#include <gtest/gtest.h>

using nexus::core::reminders::RecurrenceType;
using nexus::core::reminders::ReminderNotFoundError;
using nexus::core::reminders::ReminderStore;

namespace {

class ReminderStoreTest : public ::testing::Test {
protected:
    ReminderStore store;
};

TEST_F(ReminderStoreTest, CreateReminderAssignsIdAndIsPending) {
    auto reminder = store.createReminder("Pay rent", "Due at the start of the month", 1'700'000'000'000);
    EXPECT_FALSE(reminder.id.empty());
    EXPECT_EQ(reminder.title, "Pay rent");
    EXPECT_FALSE(reminder.fired);
    EXPECT_EQ(reminder.recurrence, RecurrenceType::None);

    auto pending = store.listPending();
    ASSERT_EQ(pending.size(), 1u);
    EXPECT_EQ(pending[0].id, reminder.id);
}

TEST_F(ReminderStoreTest, MarkFiredOnOneShotStopsItBeingPending) {
    auto reminder = store.createReminder("One-off", "", 1'700'000'000'000);
    store.markFired(reminder.id, 1'700'000'000'500);

    EXPECT_TRUE(store.listPending().empty());

    auto found = store.findReminder(reminder.id);
    ASSERT_TRUE(found.has_value());
    EXPECT_TRUE(found->fired);
}

TEST_F(ReminderStoreTest, MarkFiredOnRecurringAdvancesDueDateAndStaysPending) {
    constexpr std::int64_t oneDayMs = 24LL * 60 * 60 * 1000;
    const std::int64_t dueAt = 1'700'000'000'000;

    auto reminder = store.createReminder("Daily standup", "", dueAt, RecurrenceType::Daily);
    store.markFired(reminder.id, dueAt + 1000); // fires shortly after due

    auto pending = store.listPending();
    ASSERT_EQ(pending.size(), 1u);
    EXPECT_FALSE(pending[0].fired);
    EXPECT_EQ(pending[0].dueAtEpochMs, dueAt + oneDayMs);
}

TEST_F(ReminderStoreTest, MarkFiredOnRecurringSkipsMissedOccurrencesWhileOverdue) {
    constexpr std::int64_t oneDayMs = 24LL * 60 * 60 * 1000;
    const std::int64_t dueAt = 1'700'000'000'000;

    auto reminder = store.createReminder("Daily standup", "", dueAt, RecurrenceType::Daily);
    // Simulate firing 3.5 days late (e.g. app was closed).
    store.markFired(reminder.id, dueAt + (oneDayMs * 7) / 2);

    auto found = store.findReminder(reminder.id);
    ASSERT_TRUE(found.has_value());
    EXPECT_FALSE(found->fired);
    EXPECT_GT(found->dueAtEpochMs, dueAt + (oneDayMs * 7) / 2);
}

TEST_F(ReminderStoreTest, MarkFiredUnknownIdThrows) {
    EXPECT_THROW(store.markFired("nope", 0), ReminderNotFoundError);
}

TEST_F(ReminderStoreTest, DeleteRemovesReminder) {
    auto reminder = store.createReminder("Temp", "", 1'700'000'000'000);
    store.deleteReminder(reminder.id);

    EXPECT_FALSE(store.findReminder(reminder.id).has_value());
}

TEST_F(ReminderStoreTest, DeleteUnknownIdThrows) {
    EXPECT_THROW(store.deleteReminder("nope"), ReminderNotFoundError);
}

TEST_F(ReminderStoreTest, ListAllSortsBySoonestDueFirst) {
    store.createReminder("Later", "", 2'000);
    store.createReminder("Sooner", "", 1'000);

    auto all = store.listAll();
    ASSERT_EQ(all.size(), 2u);
    EXPECT_EQ(all[0].title, "Sooner");
    EXPECT_EQ(all[1].title, "Later");
}

TEST(ParseIso8601UtcTest, ParsesEpochZero) {
    auto ms = nexus::core::reminders::parseIso8601Utc("1970-01-01T00:00:00Z");
    ASSERT_TRUE(ms.has_value());
    EXPECT_EQ(*ms, 0);
}

TEST(ParseIso8601UtcTest, ParsesKnownTimestamp) {
    // 2026-09-05T09:30:00Z
    auto ms = nexus::core::reminders::parseIso8601Utc("2026-09-05T09:30:00Z");
    ASSERT_TRUE(ms.has_value());
    EXPECT_EQ(*ms / 1000 % 60, 0);   // seconds component
    EXPECT_GT(*ms, 0);
}

TEST(ParseIso8601UtcTest, RejectsMalformedInput) {
    EXPECT_FALSE(nexus::core::reminders::parseIso8601Utc("not a date").has_value());
    EXPECT_FALSE(nexus::core::reminders::parseIso8601Utc("2026-13-05T09:00:00Z").has_value());
    EXPECT_FALSE(nexus::core::reminders::parseIso8601Utc("2026-09-05").has_value());
}

} // namespace
