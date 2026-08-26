#include "nexus/core/profile/Initials.hpp"

#include <gtest/gtest.h>

using nexus::core::profile::computeInitials;

namespace {

TEST(InitialsTest, TwoWordNameGivesTwoInitials) {
    EXPECT_EQ(computeInitials("John Doe"), "JD");
}

TEST(InitialsTest, SingleWordNameGivesOneInitial) {
    EXPECT_EQ(computeInitials("Madonna"), "M");
}

TEST(InitialsTest, LowercaseNameIsUppercased) {
    EXPECT_EQ(computeInitials("jane smith"), "JS");
}

TEST(InitialsTest, EmptyNameReturnsPlaceholder) {
    EXPECT_EQ(computeInitials(""), "?");
}

TEST(InitialsTest, WhitespaceOnlyNameReturnsPlaceholder) {
    EXPECT_EQ(computeInitials("   "), "?");
}

TEST(InitialsTest, ThreeWordNameUsesOnlyFirstTwo) {
    EXPECT_EQ(computeInitials("Mary Jane Watson"), "MJ");
}

TEST(InitialsTest, ExtraWhitespaceBetweenWordsIsHandled) {
    EXPECT_EQ(computeInitials("  John    Doe  "), "JD");
}

} // namespace
