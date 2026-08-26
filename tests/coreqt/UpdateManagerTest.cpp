#include <gtest/gtest.h>
#include <QCoreApplication>
#include <QSignalSpy>
#include "nexus/core/diagnostics/UpdateManager.hpp"

using namespace nexus::core::diagnostics;

TEST(UpdateManagerTest, ConstructsAndHandlesInvalidUrl) {
    UpdateManager mgr("0.1.0");
    QSignalSpy errorSpy(&mgr, &UpdateManager::updateCheckFailed);

    mgr.checkForUpdates("invalid://url:bad_port");

    // Signal should emit failure for invalid URL schema/host
    EXPECT_TRUE(errorSpy.wait(1000) || errorSpy.count() > 0);
}
