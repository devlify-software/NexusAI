#pragma once

#include <QString>

namespace nexus::core::diagnostics {

/// A snapshot of real system/build information, obtained from Qt's own
/// QSysInfo (no platform-specific code of our own, no fabricated values).
/// Unlike ProcessMetrics, every field here is available on every platform
/// Qt itself supports — QSysInfo is cross-platform by design.
struct SystemInfo {
    QString osName;          // e.g. "Ubuntu 24.04.1 LTS"
    QString kernelType;      // e.g. "linux"
    QString kernelVersion;   // e.g. "6.8.0-generic"
    QString cpuArchitecture; // e.g. "x86_64"
    QString buildAbi;        // e.g. "x86_64-little_endian-lp64"
    QString qtVersion;       // e.g. "6.4.2"
    QString compilerInfo;    // determined at compile time from preprocessor macros
};

[[nodiscard]] SystemInfo currentSystemInfo();

} // namespace nexus::core::diagnostics
