#include "nexus/core/diagnostics/ProcessMetrics.hpp"

#include <gtest/gtest.h>

using nexus::core::diagnostics::currentProcessMetrics;

namespace {

#if defined(__linux__)

TEST(ProcessMetricsTest, ResidentMemoryIsReportedAndPositiveOnLinux) {
    auto metrics = currentProcessMetrics();
    ASSERT_TRUE(metrics.residentMemoryBytes.has_value());
    EXPECT_GT(*metrics.residentMemoryBytes, 0);
}

TEST(ProcessMetricsTest, ThreadCountIsReportedAndAtLeastOneOnLinux) {
    auto metrics = currentProcessMetrics();
    ASSERT_TRUE(metrics.threadCount.has_value());
    EXPECT_GE(*metrics.threadCount, 1);
}

TEST(ProcessMetricsTest, CpuTimeIsReportedAndNonNegativeOnLinux) {
    auto metrics = currentProcessMetrics();
    ASSERT_TRUE(metrics.cpuTimeSeconds.has_value());
    EXPECT_GE(*metrics.cpuTimeSeconds, 0.0);
}

TEST(ProcessMetricsTest, RepeatedCallsAreConsistentInShape) {
    // Not asserting exact equality (memory/CPU time can genuinely change
    // between calls) — just that the metric stays reportable.
    auto first = currentProcessMetrics();
    auto second = currentProcessMetrics();
    EXPECT_TRUE(first.residentMemoryBytes.has_value());
    EXPECT_TRUE(second.residentMemoryBytes.has_value());
    EXPECT_GE(*second.cpuTimeSeconds, 0.0);
}

#else

TEST(ProcessMetricsTest, ReportsUnavailableRatherThanFabricatedOnUnsupportedPlatform) {
    auto metrics = currentProcessMetrics();
    EXPECT_FALSE(metrics.residentMemoryBytes.has_value());
    EXPECT_FALSE(metrics.threadCount.has_value());
    EXPECT_FALSE(metrics.cpuTimeSeconds.has_value());
}

#endif

} // namespace
