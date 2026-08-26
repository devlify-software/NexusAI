#include "nexus/core/notifications/NotificationCenter.hpp"

#include <gtest/gtest.h>

#include <QSignalSpy>

using nexus::core::notifications::NotificationCenter;
using nexus::core::notifications::NotificationLevel;

namespace {

TEST(NotificationCenterTest, NotifyAddsToHistory) {
    NotificationCenter center;
    center.notify(NotificationLevel::Info, "Title", "Message");

    auto history = center.history();
    ASSERT_EQ(history.size(), 1u);
    EXPECT_EQ(history[0].title, "Title");
    EXPECT_EQ(history[0].message, "Message");
    EXPECT_EQ(history[0].count, 1);
}

TEST(NotificationCenterTest, HistoryIsMostRecentFirst) {
    NotificationCenter center;
    center.notify(NotificationLevel::Info, "First", "1");
    center.notify(NotificationLevel::Info, "Second", "2");

    auto history = center.history();
    ASSERT_EQ(history.size(), 2u);
    EXPECT_EQ(history[0].title, "Second");
    EXPECT_EQ(history[1].title, "First");
}

TEST(NotificationCenterTest, DuplicateActiveNotificationMergesIntoCount) {
    NotificationCenter center;
    center.notify(NotificationLevel::Success, "Layout saved", "as default");
    center.notify(NotificationLevel::Success, "Layout saved", "as default");
    center.notify(NotificationLevel::Success, "Layout saved", "as coding");

    auto history = center.history();
    ASSERT_EQ(history.size(), 1u);
    EXPECT_EQ(history[0].count, 3);
    EXPECT_EQ(history[0].message, "as coding"); // latest message wins
}

TEST(NotificationCenterTest, DifferentLevelsDoNotMerge) {
    NotificationCenter center;
    center.notify(NotificationLevel::Info, "Same Title", "a");
    center.notify(NotificationLevel::Error, "Same Title", "b");

    EXPECT_EQ(center.history().size(), 2u);
}

TEST(NotificationCenterTest, DismissedNotificationDoesNotMergeWithNewOne) {
    NotificationCenter center;
    const auto firstId = center.notify(NotificationLevel::Info, "Title", "first");
    center.dismiss(firstId);
    center.notify(NotificationLevel::Info, "Title", "second");

    auto history = center.history();
    ASSERT_EQ(history.size(), 2u);
    EXPECT_EQ(history[0].count, 1); // the new one, not merged into the dismissed one
}

TEST(NotificationCenterTest, DismissMarksNotificationDismissed) {
    NotificationCenter center;
    const auto id = center.notify(NotificationLevel::Warning, "T", "M");
    center.dismiss(id);

    EXPECT_TRUE(center.active().empty());
    EXPECT_EQ(center.history().size(), 1u); // still in history
}

TEST(NotificationCenterTest, DismissAllDismissesEverythingActive) {
    NotificationCenter center;
    center.notify(NotificationLevel::Info, "A", "1");
    center.notify(NotificationLevel::Warning, "B", "2");

    center.dismissAll();

    EXPECT_TRUE(center.active().empty());
    EXPECT_EQ(center.history().size(), 2u);
}

TEST(NotificationCenterTest, ActiveSortsCriticalFirst) {
    NotificationCenter center;
    center.notify(NotificationLevel::Info, "Info One", "x");
    center.notify(NotificationLevel::Critical, "Critical One", "y");
    center.notify(NotificationLevel::Warning, "Warning One", "z");

    auto active = center.active();
    ASSERT_EQ(active.size(), 3u);
    EXPECT_EQ(active[0].level, NotificationLevel::Critical);
}

TEST(NotificationCenterTest, SearchMatchesTitleOrMessage) {
    NotificationCenter center;
    center.notify(NotificationLevel::Info, "Export complete", "conversation.json");
    center.notify(NotificationLevel::Error, "Import failed", "bad file");

    auto results = center.search("export");
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].title, "Export complete");

    auto byMessage = center.search("bad file");
    ASSERT_EQ(byMessage.size(), 1u);
    EXPECT_EQ(byMessage[0].title, "Import failed");
}

TEST(NotificationCenterTest, SilentModeSuppressesPostedSignalButKeepsHistory) {
    NotificationCenter center;
    center.setSilentMode(true);

    QSignalSpy spy(&center, &NotificationCenter::notificationPosted);
    center.notify(NotificationLevel::Info, "Silent", "shouldn't toast");

    EXPECT_EQ(spy.count(), 0);
    EXPECT_EQ(center.history().size(), 1u); // still recorded
}

TEST(NotificationCenterTest, NonSilentModeEmitsPostedSignal) {
    NotificationCenter center;
    QSignalSpy spy(&center, &NotificationCenter::notificationPosted);

    center.notify(NotificationLevel::Info, "Loud", "should toast");

    EXPECT_EQ(spy.count(), 1);
}

TEST(NotificationCenterTest, SetSilentModeEmitsChangeSignalOnlyOnActualChange) {
    NotificationCenter center;
    QSignalSpy spy(&center, &NotificationCenter::silentModeChanged);

    center.setSilentMode(true);
    center.setSilentMode(true); // no-op, same value
    center.setSilentMode(false);

    EXPECT_EQ(spy.count(), 2);
}

TEST(NotificationCenterTest, ClearHistoryEmptiesEverything) {
    NotificationCenter center;
    center.notify(NotificationLevel::Info, "A", "1");
    center.clearHistory();

    EXPECT_TRUE(center.history().empty());
}

} // namespace
