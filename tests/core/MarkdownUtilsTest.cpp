#include "nexus/core/chat/MarkdownUtils.hpp"

#include <gtest/gtest.h>

using nexus::core::chat::extractLastCodeBlock;

namespace {

TEST(MarkdownUtilsTest, ExtractsSimpleCodeBlock) {
    const std::string markdown = "Here is code:\n```\nint main() {}\n```\nDone.";
    auto result = extractLastCodeBlock(markdown);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "int main() {}");
}

TEST(MarkdownUtilsTest, StripsLanguageInfoString) {
    const std::string markdown = "```cpp\nint x = 1;\n```";
    auto result = extractLastCodeBlock(markdown);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "int x = 1;");
}

TEST(MarkdownUtilsTest, ReturnsLastBlockWhenMultiplePresent) {
    const std::string markdown = "```\nfirst\n```\nSome text\n```\nsecond\n```";
    auto result = extractLastCodeBlock(markdown);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "second");
}

TEST(MarkdownUtilsTest, MultilineCodeBlockPreserved) {
    const std::string markdown = "```\nline1\nline2\nline3\n```";
    auto result = extractLastCodeBlock(markdown);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "line1\nline2\nline3");
}

TEST(MarkdownUtilsTest, NoCodeBlockReturnsNullopt) {
    EXPECT_FALSE(extractLastCodeBlock("Just plain text, no fences here.").has_value());
}

TEST(MarkdownUtilsTest, UnmatchedFenceReturnsNullopt) {
    EXPECT_FALSE(extractLastCodeBlock("```\nunclosed block").has_value());
}

TEST(MarkdownUtilsTest, EmptyCodeBlockReturnsEmptyString) {
    auto result = extractLastCodeBlock("```\n```");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "");
}

} // namespace
