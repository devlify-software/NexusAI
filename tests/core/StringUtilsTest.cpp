#include <gtest/gtest.h>
#include "nexus/core/utils/StringUtils.hpp"

TEST(StringUtilsTest, TrimsAndFormatsString) {
    std::string raw = "  Hello NexusAI  \n";
    EXPECT_EQ(nexus::core::utils::StringUtils::trim(raw), "Hello NexusAI");
    EXPECT_EQ(nexus::core::utils::StringUtils::toLower("NexusAI"), "nexusai");
    EXPECT_EQ(nexus::core::utils::StringUtils::toUpper("NexusAI"), "NEXUSAI");
}
