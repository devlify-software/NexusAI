#pragma once

#include <QString>
#include <filesystem>
#include <string>

namespace nexus::core::diagnostics {

class CrashHandler {
public:
    /// Installs crash handlers for SIGSEGV, SIGABRT, SIGFPE, SIGILL.
    static void install();

    /// Generates a diagnostic zip archive / bundle containing app logs, crash reports, system hardware info, and active configuration (with API keys masked).
    static QString exportDiagnosticReport(const std::filesystem::path& targetZipOrDir);

    /// Returns the path to the crash dump log file.
    static QString lastCrashDumpPath();
};

} // namespace nexus::core::diagnostics
