#pragma once

#include <cstdint>
#include <optional>

namespace nexus::core::diagnostics {

/// A snapshot of this process's own resource usage. Every field is
/// std::nullopt on platforms where this isn't implemented — reported as
/// genuinely unavailable rather than filled with a fabricated or
/// misleading placeholder number.
///
/// Currently implemented on Linux only (via /proc/self/status and
/// /proc/self/stat). Windows and macOS need different APIs
/// (GetProcessMemoryInfo / task_info respectively) that haven't been
/// written yet — a real gap, not a hidden one.
struct ProcessMetrics {
    /// Resident set size (physical memory currently in use), in bytes.
    std::optional<std::int64_t> residentMemoryBytes;

    /// Number of threads currently in this process.
    std::optional<int> threadCount;

    /// Cumulative user+system CPU time this process has consumed since it
    /// started, in seconds. This is total CPU time consumed, not a
    /// percentage/rate — computing a rate requires two samples and a time
    /// delta, which is the caller's job if wanted.
    std::optional<double> cpuTimeSeconds;
};

/// Reads a fresh snapshot of the current process's resource usage.
[[nodiscard]] ProcessMetrics currentProcessMetrics();

} // namespace nexus::core::diagnostics
