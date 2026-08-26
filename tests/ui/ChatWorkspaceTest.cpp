#include "nexus/ui/chat/ChatWorkspace.hpp"

#include <gtest/gtest.h>

using nexus::ui::chat::ChatWorkspace;

namespace {

TEST(ChatWorkspaceTest, ConstructsWithoutCrashing) {
    EXPECT_NO_THROW({
        ChatWorkspace workspace;
        (void)workspace;
    });
}

} // namespace
