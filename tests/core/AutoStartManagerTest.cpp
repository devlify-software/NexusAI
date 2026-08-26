#include "nexus/core/diagnostics/AutoStartManager.hpp"

#include <gtest/gtest.h>

using nexus::core::diagnostics::AutoStartManager;

TEST(AutoStartManagerTest, CanToggleAutoStartWithoutCrashing) {
    const bool initial = AutoStartManager::isAutoStartEnabled();
    
    // Toggle on
    EXPECT_TRUE(AutoStartManager::setAutoStartEnabled(true));
    EXPECT_TRUE(AutoStartManager::isAutoStartEnabled());

    // Toggle off
    EXPECT_TRUE(AutoStartManager::setAutoStartEnabled(false));
    EXPECT_FALSE(AutoStartManager::isAutoStartEnabled());

    // Restore initial state
    AutoStartManager::setAutoStartEnabled(initial);
}
