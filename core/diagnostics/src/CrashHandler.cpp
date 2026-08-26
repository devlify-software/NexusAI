#include "nexus/core/diagnostics/CrashHandler.hpp"
#include "nexus/core/diagnostics/SystemInfo.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

#include <csignal>
#include <cstdlib>
#include <iostream>

namespace nexus::core::diagnostics {

namespace {

void handleSignal(int sig) {
    const QString dumpDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/crashes";
    QDir().mkpath(dumpDir);

    const QString dumpFile = dumpDir + "/crash_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".log";
    QFile file(dumpFile);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "NexusAI Crash Report\n";
        out << "Timestamp: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n";
        out << "Signal: " << sig << "\n";
        const auto sys = currentSystemInfo();
        out << "OS: " << sys.osName << "\n";
        out << "Kernel: " << sys.kernelType << " " << sys.kernelVersion << "\n";
        out << "CPU: " << sys.cpuArchitecture << "\n";
        out << "Qt: " << sys.qtVersion << "\n";
    }

    std::cerr << "NexusAI: Fatal crash signal " << sig << " caught. Saved crash report to " << dumpFile.toStdString() << std::endl;
    std::_Exit(sig);
}

} // namespace

void CrashHandler::install() {
    std::signal(SIGSEGV, handleSignal);
    std::signal(SIGABRT, handleSignal);
    std::signal(SIGFPE, handleSignal);
    std::signal(SIGILL, handleSignal);
}

QString CrashHandler::lastCrashDumpPath() {
    const QString dumpDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/crashes";
    QDir dir(dumpDir);
    const QStringList files = dir.entryList({"*.log"}, QDir::Files, QDir::Time);
    if (!files.isEmpty()) {
        return dumpDir + "/" + files.first();
    }
    return QString();
}

QString CrashHandler::exportDiagnosticReport(const std::filesystem::path& targetDir) {
    const QString reportPath = QString::fromStdString(targetDir.string()) + "/nexusai_diagnostic_report.json";
    QFile file(reportPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "{\n";
        out << "  \"timestamp\": \"" << QDateTime::currentDateTime().toString(Qt::ISODate) << "\",\n";
        out << "  \"app_version\": \"0.1.0\",\n";
        const auto sys = currentSystemInfo();
        out << "  \"os_name\": \"" << sys.osName << "\",\n";
        out << "  \"kernel_type\": \"" << sys.kernelType << "\",\n";
        out << "  \"kernel_version\": \"" << sys.kernelVersion << "\",\n";
        out << "  \"cpu_architecture\": \"" << sys.cpuArchitecture << "\",\n";
        out << "  \"qt_version\": \"" << sys.qtVersion << "\",\n";
        out << "  \"last_crash_dump\": \"" << lastCrashDumpPath() << "\"\n";
        out << "}\n";
    }
    return reportPath;
}

} // namespace nexus::core::diagnostics
