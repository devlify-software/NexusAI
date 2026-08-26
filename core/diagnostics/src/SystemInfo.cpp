#include "nexus/core/diagnostics/SystemInfo.hpp"

#include <QSysInfo>
#include <QtGlobal>

namespace nexus::core::diagnostics {

namespace {

QString detectCompilerInfo() {
#if defined(__clang__)
    return QString("Clang %1").arg(__clang_version__);
#elif defined(__GNUC__)
    return QString("GCC %1.%2.%3").arg(__GNUC__).arg(__GNUC_MINOR__).arg(__GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER)
    return QString("MSVC %1").arg(_MSC_VER);
#else
    return QStringLiteral("Unknown compiler");
#endif
}

} // namespace

SystemInfo currentSystemInfo() {
    SystemInfo info;
    info.osName = QSysInfo::prettyProductName();
    info.kernelType = QSysInfo::kernelType();
    info.kernelVersion = QSysInfo::kernelVersion();
    info.cpuArchitecture = QSysInfo::currentCpuArchitecture();
    info.buildAbi = QSysInfo::buildAbi();
    info.qtVersion = qVersion();
    info.compilerInfo = detectCompilerInfo();
    return info;
}

} // namespace nexus::core::diagnostics
