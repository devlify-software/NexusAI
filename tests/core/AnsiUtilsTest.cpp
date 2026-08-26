#include "nexus/core/terminal/AnsiUtils.hpp"

#include <gtest/gtest.h>

using nexus::core::terminal::stripAnsiEscapeCodes;

namespace {

TEST(AnsiUtilsTest, PlainTextPassesThroughUnchanged) {
    EXPECT_EQ(stripAnsiEscapeCodes("hello world"), "hello world");
}

TEST(AnsiUtilsTest, StripsColorCsiSequence) {
    // "\x1b[31mred text\x1b[0m" -> "red text"
    EXPECT_EQ(stripAnsiEscapeCodes("\x1b[31mred text\x1b[0m"), "red text");
}

TEST(AnsiUtilsTest, StripsCursorMovementCsiSequence) {
    EXPECT_EQ(stripAnsiEscapeCodes("abc\x1b[2Kdef"), "abcdef");
}

TEST(AnsiUtilsTest, StripsOscSequenceTerminatedByBel) {
    EXPECT_EQ(stripAnsiEscapeCodes("\x1b]0;window title\x07visible text"), "visible text");
}

TEST(AnsiUtilsTest, StripsOscSequenceTerminatedByEscBackslash) {
    EXPECT_EQ(stripAnsiEscapeCodes("\x1b]0;title\x1b\\visible"), "visible");
}

TEST(AnsiUtilsTest, HandlesMultipleSequencesInOneString) {
    EXPECT_EQ(stripAnsiEscapeCodes("\x1b[1mBold\x1b[0m and \x1b[31mRed\x1b[0m"), "Bold and Red");
}

TEST(AnsiUtilsTest, EmptyStringReturnsEmpty) {
    EXPECT_EQ(stripAnsiEscapeCodes(""), "");
}

TEST(AnsiUtilsTest, TrailingUnterminatedEscapeIsDropped) {
    EXPECT_EQ(stripAnsiEscapeCodes("text\x1b["), "text");
}

} // namespace
