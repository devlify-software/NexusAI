#include "nexus/core/commands/CommandRegistry.hpp"

#include <gtest/gtest.h>

using nexus::core::commands::Command;
using nexus::core::commands::CommandRegistry;
using nexus::core::commands::DuplicateCommandError;
using nexus::core::commands::scoreFuzzyMatch;

namespace {

TEST(FuzzyMatchTest, ExactMatchScoresHighest) {
    EXPECT_GT(scoreFuzzyMatch("Toggle Sidebar", "toggle sidebar"), 900);
}

TEST(FuzzyMatchTest, PrefixMatchScoresAboveSubsequence) {
    const int prefixScore = scoreFuzzyMatch("Toggle Sidebar", "Toggle");
    const int subsequenceScore = scoreFuzzyMatch("Toggle Sidebar", "Tgl Sdbr");
    EXPECT_GT(prefixScore, subsequenceScore);
}

TEST(FuzzyMatchTest, SubstringMatchScoresAboveSubsequence) {
    const int substringScore = scoreFuzzyMatch("Open AI Chat", "AI Chat");
    const int subsequenceScore = scoreFuzzyMatch("Open AI Chat", "OAC");
    EXPECT_GT(substringScore, subsequenceScore);
}

TEST(FuzzyMatchTest, NonSubsequenceScoresZero) {
    EXPECT_EQ(scoreFuzzyMatch("Toggle Sidebar", "xyz123"), 0);
}

TEST(FuzzyMatchTest, EmptyQueryMatchesEverything) {
    EXPECT_GT(scoreFuzzyMatch("Anything At All", ""), 0);
}

TEST(FuzzyMatchTest, CaseInsensitive) {
    EXPECT_EQ(scoreFuzzyMatch("Toggle Sidebar", "TOGGLE"), scoreFuzzyMatch("Toggle Sidebar", "toggle"));
}

class CommandRegistryTest : public ::testing::Test {
protected:
    Command makeCommand(std::string id, std::string title, std::string category = "Test") {
        return Command{std::move(id), std::move(title), std::move(category), []() {}};
    }
};

TEST_F(CommandRegistryTest, RegisterAndFind) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.a", "Command A"));

    auto found = registry.find("cmd.a");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->title, "Command A");
}

TEST_F(CommandRegistryTest, DuplicateIdThrows) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.a", "Command A"));
    EXPECT_THROW(registry.registerCommand(makeCommand("cmd.a", "Different Title")),
                DuplicateCommandError);
}

TEST_F(CommandRegistryTest, EmptyIdThrows) {
    CommandRegistry registry;
    EXPECT_THROW(registry.registerCommand(makeCommand("", "No Id")), std::invalid_argument);
}

TEST_F(CommandRegistryTest, MissingActionThrows) {
    CommandRegistry registry;
    Command command{"cmd.noop", "No Action", "Test", nullptr};
    EXPECT_THROW(registry.registerCommand(std::move(command)), std::invalid_argument);
}

TEST_F(CommandRegistryTest, ExecuteInvokesAction) {
    CommandRegistry registry;
    bool invoked = false;
    registry.registerCommand(Command{"cmd.run", "Run", "Test", [&invoked]() { invoked = true; }});

    registry.execute("cmd.run");
    EXPECT_TRUE(invoked);
}

TEST_F(CommandRegistryTest, ExecuteUnknownIdThrows) {
    CommandRegistry registry;
    EXPECT_THROW(registry.execute("does.not.exist"), std::out_of_range);
}

TEST_F(CommandRegistryTest, UnregisterRemovesCommand) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.a", "Command A"));
    registry.unregisterCommand("cmd.a");

    EXPECT_FALSE(registry.find("cmd.a").has_value());
}

TEST_F(CommandRegistryTest, SearchRanksExactMatchFirst) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.settings", "Open Settings"));
    registry.registerCommand(makeCommand("cmd.set", "Set"));

    auto results = registry.search("Set");
    ASSERT_FALSE(results.empty());
    EXPECT_EQ(results.front().command.id, "cmd.set");
}

TEST_F(CommandRegistryTest, SearchWithEmptyQueryReturnsAllSortedByTitle) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.b", "Bravo"));
    registry.registerCommand(makeCommand("cmd.a", "Alpha"));

    auto results = registry.search("");
    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].command.title, "Alpha");
    EXPECT_EQ(results[1].command.title, "Bravo");
}

TEST_F(CommandRegistryTest, ExecuteRecordsHistory) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.a", "Command A"));
    registry.registerCommand(makeCommand("cmd.b", "Command B"));

    registry.execute("cmd.a");
    registry.execute("cmd.b");

    auto history = registry.history();
    ASSERT_EQ(history.size(), 2u);
    EXPECT_EQ(history[0].id, "cmd.a");
    EXPECT_EQ(history[1].id, "cmd.b");
}

TEST_F(CommandRegistryTest, FailedExecuteDoesNotRecordHistory) {
    CommandRegistry registry;
    EXPECT_THROW(registry.execute("does.not.exist"), std::out_of_range);
    EXPECT_TRUE(registry.history().empty());
}

TEST_F(CommandRegistryTest, ClearHistoryEmptiesIt) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.a", "Command A"));
    registry.execute("cmd.a");
    ASSERT_FALSE(registry.history().empty());

    registry.clearHistory();
    EXPECT_TRUE(registry.history().empty());
}

TEST_F(CommandRegistryTest, HistoryIsCappedAtMaxEntries) {
    CommandRegistry registry;
    registry.registerCommand(makeCommand("cmd.a", "Command A"));
    for (int i = 0; i < 60; ++i) {
        registry.execute("cmd.a");
    }
    EXPECT_LE(registry.history().size(), 50u);
}

} // namespace
