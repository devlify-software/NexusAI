#include "nexus/core/diagnostics/SystemInfo.hpp"

#include <gtest/gtest.h>

using nexus::core::diagnostics::currentSystemInfo;

namespace {

TEST(SystemInfoTest, OsNameIsNotEmpty) {
    EXPECT_FALSE(currentSystemInfo().osName.isEmpty());
}

TEST(SystemInfoTest, QtVersionIsReported) {
    // Should be a real "X.Y.Z"-shaped version string, not empty/placeholder.
    const auto info = currentSystemInfo();
    EXPECT_FALSE(info.qtVersion.isEmpty());
    EXPECT_TRUE(info.qtVersion.contains('.'));
}

TEST(SystemInfoTest, CpuArchitectureIsReported) {
    EXPECT_FALSE(currentSystemInfo().cpuArchitecture.isEmpty());
}

TEST(SystemInfoTest, CompilerInfoIsReported) {
    // This binary was actually compiled by something — verify we detected
    // a real compiler name, not the "Unknown compiler" fallback.
    const auto info = currentSystemInfo();
    EXPECT_FALSE(info.compilerInfo.isEmpty());
    EXPECT_NE(info.compilerInfo, "Unknown compiler");
}

TEST(SystemInfoTest, KernelTypeIsReported) {
    EXPECT_FALSE(currentSystemInfo().kernelType.isEmpty());
}

} // namespace
