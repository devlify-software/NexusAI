#include "nexus/core/diagnostics/ProcessMetrics.hpp"

#if defined(__linux__)
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>
#endif

namespace nexus::core::diagnostics {

#if defined(__linux__)

namespace {

std::optional<std::int64_t> readVmRssBytes() {
    std::ifstream status("/proc/self/status");
    if (!status.is_open()) {
        return std::nullopt;
    }
    std::string line;
    while (std::getline(status, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            std::istringstream lineStream(line.substr(6));
            std::int64_t kilobytes = 0;
            if (lineStream >> kilobytes) {
                return kilobytes * 1024;
            }
            return std::nullopt;
        }
    }
    return std::nullopt;
}

std::optional<int> readThreadCount() {
    std::ifstream status("/proc/self/status");
    if (!status.is_open()) {
        return std::nullopt;
    }
    std::string line;
    while (std::getline(status, line)) {
        if (line.rfind("Threads:", 0) == 0) {
            std::istringstream lineStream(line.substr(8));
            int count = 0;
            if (lineStream >> count) {
                return count;
            }
            return std::nullopt;
        }
    }
    return std::nullopt;
}

std::optional<double> readCpuTimeSeconds() {
    std::ifstream stat("/proc/self/stat");
    if (!stat.is_open()) {
        return std::nullopt;
    }
    std::string content;
    std::getline(stat, content);

    // Field 2 is the process name in parentheses and may itself contain
    // spaces (e.g. "(my program)"), so start parsing after its closing
    // paren rather than by naive whitespace-splitting from the start.
    const auto closeParen = content.rfind(')');
    if (closeParen == std::string::npos) {
        return std::nullopt;
    }

    std::istringstream rest(content.substr(closeParen + 1));
    // After the name: field 3 is state, then fields 4.. follow. utime is
    // field 14 overall, stime is field 15 — i.e. the 12th and 13th tokens
    // in `rest` (since `rest` starts at field 3).
    std::string token;
    long utimeTicks = 0;
    long stimeTicks = 0;
    for (int fieldIndex = 3; fieldIndex <= 15; ++fieldIndex) {
        if (!(rest >> token)) {
            return std::nullopt;
        }
        if (fieldIndex == 14) {
            utimeTicks = std::stol(token);
        } else if (fieldIndex == 15) {
            stimeTicks = std::stol(token);
        }
    }

    const long ticksPerSecond = sysconf(_SC_CLK_TCK);
    if (ticksPerSecond <= 0) {
        return std::nullopt;
    }
    return static_cast<double>(utimeTicks + stimeTicks) / static_cast<double>(ticksPerSecond);
}

} // namespace

ProcessMetrics currentProcessMetrics() {
    ProcessMetrics metrics;
    metrics.residentMemoryBytes = readVmRssBytes();
    metrics.threadCount = readThreadCount();
    metrics.cpuTimeSeconds = readCpuTimeSeconds();
    return metrics;
}

#else

ProcessMetrics currentProcessMetrics() {
    // Not yet implemented for this platform (needs GetProcessMemoryInfo on
    // Windows, task_info/proc_pid_rusage on macOS) — every field stays
    // std::nullopt rather than reporting a fabricated number.
    return ProcessMetrics{};
}

#endif

} // namespace nexus::core::diagnostics
